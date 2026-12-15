#include "RecordingScheduler.hpp"
#include <Intro/HookConsole/HookConsole.hpp>
#include <Support/TimeController/TimeController.hpp>

MulNX::CoTask RecordingScheduler::BasePrepare(const RecordUnit& unit, bool& ok)const {
    ok = false;
    this->AsyncCommand("spec_mode 4");
    bool mode4 = false;
    co_await this->WaitTimed(mode4, 3000, [&]() {
        auto o = this->CS2Entitys->TryGetObservingSteam64UID();
        if (o.has_value())return false;
        return true;
        });
    this->LogInfo(std::format("汇报当前片段信息---UID:{},开始tick:{},结束tick:{}",
        unit.uid, unit.startTick, unit.endTick));
    // 首先暂停Demo
    if (!this->CS2Time->IsDemoPaused()) {
        this->LogInfo("当前Demo未暂停，尝试暂停");
        for (int i = 0;;++i) {
            this->AsyncCommand("demo_pause");
            bool ok;
            co_await this->WaitTimed(ok, 500, [&]() {
                return this->CS2Time->IsDemoPaused();
                });
            if (ok) {
                this->LogInfo("已经暂停，下一步");
                break;
            }
            else if (i < 3) {
                this->LogWarning("暂停失败，继续尝试暂停");
                continue;
            }
            else {
                this->LogError("多次暂停尝试失败，丢弃一个片段");
                co_return;
            }
        }
    }
    else {
        this->LogInfo("当前Demo已暂停，继续步骤");
    }
    auto tick10before = unit.startTick - 10;
    this->AsyncCommand(std::format("demo_gototick {}", tick10before));
    // 等待跳转完成
    MulNX::Message* gotoCplt = nullptr;
    co_await this->WaitMsgForever("Demo/GotoTick/Complete"_hash, gotoCplt);
    auto&& [jmped] = gotoCplt->Access<int>();
    if (jmped != tick10before) {
        this->LogError(std::format("期望跳到tick:{} 而接收到了跳转到tick:{}，已丢弃此片段",
            tick10before, jmped));
        co_return;
    }
    // 跳转到稍微靠前的时间点，刷新雷达状态等等
    int beforeRecord = unit.startTick - 150;
    this->AsyncCommand(std::format("demo_gototick {}", beforeRecord));
    // 等待跳转完成
    MulNX::Message* gotoCplt2 = nullptr;
    co_await this->WaitMsgForever("Demo/GotoTick/Complete"_hash, gotoCplt2);
    auto&& [jmped2] = gotoCplt2->Access<int>();
    if (jmped2 != beforeRecord) {
        this->LogError(std::format("期望跳到tick:{}而接收到了跳转到tick:{}，已丢弃此片段",
            beforeRecord, jmped2));
        co_return;
    }
    auto now = std::chrono::steady_clock::now();
    // 验证音视频系统状态，让这个验证和等待共享等待时间，最少总计两秒
    if (this->pMediaState->IsBusy()) {
        this->LogWarning("音视频系统忙碌，正在等待结束。如果在录制状态中，用户可能需要手动停止录制。");
        co_await this->WaitUntil([&]() {
            return !this->pMediaState->IsBusy();
            });
    }
    co_await this->WaitUntil([&]() {
        auto elapsed = std::chrono::steady_clock::now() - now;
        return elapsed >= std::chrono::seconds(2);
        });
    ok = true;
}
MulNX::CoTask RecordingScheduler::BaseBegin(const RecordUnit& unit, bool& ok)const {
    ok = false;
    int beforeRecord = unit.startTick - 150;
    // 恢复Demo播放
    for (int i = 0;;++i) {
        bool ok = false;
        this->AsyncCommand("demo_resume");
        co_await this->WaitTimed(ok, 500, [&]() {
            // 这里直接验证有没有向下走，如果走了自然播放了
            return this->CS2Time->GetDemoTick() > beforeRecord;
            });
        if (ok) {
            break;
        }
        else if (i < 3) {
            this->LogWarning("正在等待回复播放");
            continue;
        }
        else {
            this->LogError("多次尝试恢复播放未成功，丢弃一个片段");
            co_return;
        }
    }
    // 预留录制前钩子
    this->PublishSync("Hook/ClearForSee"_hash);
    // 等待播放到片段起点
    for (int i = 0;;++i) {
        bool ok = false;
        co_await this->WaitTimed(ok, 2500, [&]() {
            return this->CS2Time->GetDemoTick() > unit.startTick - 5 &&
                std::abs(unit.startTick - this->CS2Time->GetDemoTick()) <= 32;
            });
        if (ok) {
            break;
        }
        else if (i < 2) {
            this->LogWarning("正在等待播放到指定位置");
            continue;
        }
        else {
            this->LogError("多次等待播放到指定位置尝试均未成功，丢弃一个片段");
            co_return;
        }
    }
    ok = true;
}
bool RecordingScheduler::BaseKeepRecordCheck(const RecordUnit& unit, bool& recordSucc)const {
    if (this->forceStop.load(std::memory_order_acquire) == true) {
        this->forceStop.store(false, std::memory_order_release);
        this->LogWarning("外部请求强制停止录制");
        return false;
    }
    const int curTick = this->CS2Time->GetDemoTick();
    if (curTick < 5) {
        this->LogWarning(std::format("当前tick={}，意外地小于5，继续等待", curTick));
        return true;
    }
    if (curTick >= unit.endTick) {
        this->LogInfo(std::format("当前tick={}，已经超过录制终点tick={}，结束录制",
            curTick, unit.endTick));
        recordSucc = true;
        return false;
    }
    if (curTick < unit.startTick - 5) {
        this->LogError(std::format("当前tick={}，意外地小于录制起点tick={}，丢弃录制",
            curTick, unit.startTick));
        return false;
    }
    if (this->CS2Time->IsDemoPaused()) {
        auto endTick = this->CS2Time->GetDemoLastTick();
        if (std::abs(curTick - endTick) < 100) {
            this->LogInfo(std::format("当前Demo在Demo尾tick {} 附近 {} 暂停，完成此片段录制", endTick, curTick));
            recordSucc = true;
            return false;
        }
        else {
            this->LogError(std::format("当前Demo {} 暂停，注意Demo尾tick为 {}，终止此片段录制", curTick, endTick));
            return false;
        }
    }
    return true;
}