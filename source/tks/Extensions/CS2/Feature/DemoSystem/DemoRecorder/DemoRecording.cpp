#include "DemoRecorder.hpp"
#include <Intro/HookConsole/HookConsole.hpp>
#include <Support/TimeController/TimeController.hpp>

MulNX::CoTask DemoRecorder::Main() {
    while (true) {
        co_await this->WaitUntil([&]()->bool { return this->moduleActive.load(std::memory_order_acquire); });
        while (this->moduleActive.load(std::memory_order_acquire)) {
            co_await this->OnLoop();
        }
    }
}
MulNX::CoTask DemoRecorder::OnLoop() {
    std::optional<std::pair<std::shared_ptr<const Demo::Record::Pass>, size_t>> o = std::nullopt;
    co_await this->GoNextTask(o);
    if (!o.has_value()) {
        this->LogWarning("没有更多的录制任务，模块将自动关闭");
        this->moduleActive.store(false, std::memory_order_release);
        co_return;
    }
    const auto& [pass, index] = *o;
    const auto& rTask = pass->rTasks.at(index);
    fs::path outputDir{};
    {
        std::shared_lock lock(this->smutex);
        outputDir = this->dirOutput / this->subOutput;
    }
    MulNX::Message msg("Demo/Record/Task/End"_hash);
    auto&& [recordSucc, pPass, iIndex, drop, pOutputDir] =
        msg.Access<bool, const Demo::Record::Pass*, size_t, bool, const fs::path*>();
    recordSucc = false;
    pPass = pass.get();
    iIndex = index;
    drop = false;
    pOutputDir = &outputDir;

    // 检验窗口安全
    if (rTask.tickStart < 151) {
        this->LogError(std::format("错误的录制窗口起点：{} ，已丢弃：{}", rTask.tickStart, rTask.desc));
        drop = true;
        this->PublishSync(msg);
        co_return;
    }
    this->LogInfo("进行新片段录制");

    try {
        co_await this->RecordOne(rTask, recordSucc, outputDir);
    }
    catch (const std::exception& e) {
        this->LogError(std::format("录制过程中出现异常 {} ，已丢弃一个片段：{}", e.what(), rTask.desc));
    }
    this->PublishSync(msg);
}

MulNX::CoTask DemoRecorder::EnsurePassChange() {
    std::shared_ptr<Demo::Record::Pass> tryPass = nullptr;
    {
        std::unique_lock lock(this->smutex);
        if (this->recordPasses.empty())co_return;
        tryPass = this->recordPasses.front();
    }
    // 尝试发生Pass切换
    auto pNowPlaying = this->pDemSys->GetCurrentPlayingDemo();
    bool needChange = false;
    if (!pNowPlaying) {
        needChange = true;
    }
    else if (pNowPlaying->first != tryPass->kPath || pNowPlaying->second != tryPass->demoFileName) {
        needChange = true;
        this->AsyncCommand("disconnect");
        std::chrono::steady_clock::time_point lastSent = std::chrono::steady_clock::now();
        co_await this->WaitUntil([&]() -> bool {
            if (!this->CS2Time->IsPlayingDemo()) return true;
            auto now = std::chrono::steady_clock::now();
            if (now - lastSent >= std::chrono::seconds(5)) {
                this->AsyncCommand("disconnect");
                lastSent = now;
            }
            return false;
            });
    }
    if (needChange) {
        for (int i = 0;;++i) {
            auto dir = this->Path()->PathGetFromKey(tryPass->kPath);
            if (!dir.has_value())MulNX::ErrorTerminate(std::format("路径Key无效：{}", tryPass->kPath));
            auto path = *dir / tryPass->demoFileName;
            this->LogInfo(std::format("尝试为新Pass切换到指定Demo：{}", path.string()));
            // 这个检验是防止在新Demo切换过程中发新playdemo
            if (this->CS2Time->IsPlayingDemo() == false) {
                this->AsyncCommand(std::format("playdemo \"{}\"", path.string()));
            }
            bool ok;
            auto nowTick = this->CS2Time->GetDemoTick();
            co_await this->WaitTimed(ok, 5000, [&]() {
                auto pNow = this->pDemSys->GetCurrentPlayingDemo();
                if (!pNow)return false;
                if (pNow->first != tryPass->kPath || pNow->second != tryPass->demoFileName) return false;
                auto curTick = this->CS2Time->GetDemoTick();
                if (curTick < 17 || std::abs(curTick - nowTick) < 64)return false; // 0x11
                if (!this->CS2Time->IsPlayingDemo())return false;
                return true;
                });
            if (ok) {
                this->LogInfo("切换Demo成功");
                break;
            }
            else if (i < 5) {
                this->LogWarning("切换尚未完成，继续尝试");
                continue;
            }
            else {
                this->LogError("多次尝试切换失败");
                co_return;
            }
        }
    }
    {
        std::unique_lock lock(this->smutex);
        if (this->recordPasses.empty() || this->recordPasses.front() != tryPass) {
            co_return;
        }
        this->recordPasses.pop_front();
        this->currentPass.store(tryPass, std::memory_order_release);
    }
    co_await this->WaitMilliseconds(1000);
}

MulNX::CoTask DemoRecorder::GoNextTask(std::optional<std::pair<std::shared_ptr<const Demo::Record::Pass>, size_t>>& out) {
    std::shared_ptr<const Demo::Record::Pass> curPass = this->currentPass.load(std::memory_order_acquire);
    while (true) {
        if (!curPass) {
            co_await this->EnsurePassChange();
            curPass = this->currentPass.load(std::memory_order_acquire);
            if (!curPass)co_return;
            this->indexTask.store(-1, std::memory_order_release);
        }

        int curIdx = this->indexTask.load(std::memory_order_acquire);
        int nextIdx = curIdx + 1;
        this->LogInfo(std::format("拾取循环状态：pass={} indexTask={}/{}",
            curPass->demoFileName, curIdx, curPass->rTasks.size()));

        if (nextIdx < curPass->rTasks.size()) {
            out = { curPass ,nextIdx };
            this->indexTask.store(nextIdx, std::memory_order_release);
            const auto& t = curPass->rTasks[nextIdx];
            this->LogInfo(std::format("拾取任务 pass={} index={}/{} tick={}-{} uid={}",
                curPass->demoFileName, nextIdx, curPass->rTasks.size(),
                t.tickStart, t.tickEnd, t.uid));
            co_return;
        }
        this->LogSucc(std::format("录制Pass已经完整结束：{}", curPass->demoFileName));
        this->AsyncCommand("demo_pause");
        this->currentPass.store(nullptr, std::memory_order_release);
        this->indexTask.store(-1, std::memory_order_release);
        curPass = nullptr;
    }
}

MulNX::CoTask DemoRecorder::RecordOne(const Demo::Record::Task& rTask, bool& recordSucc, const fs::path& outputDir)const {
    auto [unit, rUnit] = MulNX::Message::Create<MulNX::NetExt>("Record/Unit/Request"_hash);
    auto&& [startTick, endTick, uid] = unit.Access<int, int, Steam64UID>();

    startTick = rTask.tickStart;
    endTick = rTask.tickEnd;
    uid = rTask.uid;

    rUnit->str1 = outputDir.string();
    rUnit->str2 = rTask.fileNameNoExt;
    rUnit->str3 = {};

    co_await this->WaitUntil([&]() {
        return !this->pRecordingScheduler->IsBusy();
        });
    this->PublishAsync(std::move(unit));

    while(true) {
        MulNX::Message* pState = nullptr;
        co_await this->WaitMsgForever("Record/Unit/State"_hash, pState);
        auto pExt = pState->asp.get<MulNX::NetExt>();
        if(!pExt) {
            this->LogError("Record/Unit/State消息缺少NetExt");
            continue;
        }
        if(pExt->str1 != outputDir.string() || pExt->str2 != rTask.fileNameNoExt)continue;
        auto&& [succ] = pState->Access<bool>();
        recordSucc = succ;
        co_return;
    }
}