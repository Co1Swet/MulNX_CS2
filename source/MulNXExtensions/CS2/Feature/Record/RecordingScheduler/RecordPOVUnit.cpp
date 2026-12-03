#include "RecordingScheduler.hpp"
#include <Support/TimeController/TimeController.hpp>

MulNX::CoTask RecordingScheduler::CoSetOBTarget(bool& ok, Steam64UID target)const {
    ok = false;
    // 设置观战目标
    for (int i = 0;i < 3;++i) {
        auto obUID = this->CS2Entitys->TryGetObservingSteam64UID();
        if (!obUID || *obUID != target) {
            // 发送设置观察目标消息
            MulNX::Message specMsg("Observe/SpecSteam64UID"_hash);
            auto&& [uidRef] = specMsg.Access<Steam64UID>();
            uidRef = target;
            this->PublishAsync(std::move(specMsg));
        }
        co_await this->WaitTimed(ok, 500, [&]() {
            auto obUID = this->CS2Entitys->TryGetObservingSteam64UID();
            if (!obUID || *obUID != target)return false;
            return true;
            });
        if (ok)break;
        this->LogWarning("观战设置失败，重新尝试");
    }
}

MulNX::CoTask RecordingScheduler::RecordPOVUnit(const RecordUnit& unit, bool& recordSucc)const {
    bool ok = false;
    co_await this->BasePrepare(unit, ok);
    if (!ok) {
        this->LogError(std::format("录制预准备失败，丢弃片段：{}", unit.fileNameNoExt));
        co_return;
    }
    co_await this->CoSetOBTarget(ok, unit.uid);
    if (!ok) {
        this->LogError("多次尝试设置观战失败！丢弃一个片段");
        co_return;
    }
    this->LogInfo(std::format("已经设置观战目标：{}", unit.uid));
    co_await this->BaseBegin(unit, ok);
    if (!ok) {
        this->LogError(std::format("录制预开始失败，丢弃片段：{}", unit.fileNameNoExt));
        co_return;
    }
    auto [msg, rp] = MulNX::Message::Create<MulNX::NetExt>("Media/Record/Start"_hash);
    rp->str1 = (unit.outputDir / (unit.fileNameNoExt + *this->pMediaState->fileSuffix.load(std::memory_order_acquire))).string();
    this->PublishAsync(std::move(msg));
    auto StopRecord = scope_exit([&]() {
        // 停止录制
        this->PublishAsync("Media/Record/Stop"_hash);
        if (recordSucc) {
            this->LogSucc(std::format("{} 录制正常结束", unit.fileNameNoExt));
        }
        else {
            this->LogError(std::format("{} 录制异常结束", unit.fileNameNoExt));
        }
        });
    
    // 输出提示信息
    this->LogSucc(std::format("已经请求录制玩家第一人称POV：{}", unit.fileNameNoExt));
    std::optional<int> observingMismatchSinceTick;
    co_await this->WaitUntil([&] {
        return !this->OnRecordingPlayer(unit, recordSucc, observingMismatchSinceTick);
        });
}

bool RecordingScheduler::OnRecordingPlayer(const RecordUnit& unit, bool& recordSucc,
    std::optional<int>& observingMismatchSinceTick)const {
    
    const int curTick = this->CS2Time->GetDemoTick();
    if (unit.uid != 0) {
        auto obUID = this->CS2Entitys->TryGetObservingSteam64UID();
        if (!obUID || *obUID != unit.uid) {
            constexpr int mismatchTimeoutTicks = 2.25f * 64;
            if (!observingMismatchSinceTick) {
                observingMismatchSinceTick = curTick;
                this->LogWarning(std::format("当前观战目标={}，意外地不等于录制目标={}，等待目标恢复（超时{} tick）",
                    obUID ? std::to_string(*obUID) : "无", unit.uid, mismatchTimeoutTicks));
            }
            else if (curTick - *observingMismatchSinceTick >= mismatchTimeoutTicks) {
                this->LogError(std::format("当前观战目标持续不等于录制目标超过{} tick，当前目标={}，录制目标={}，结束当前片段录制",
                    mismatchTimeoutTicks,
                    obUID ? std::to_string(*obUID) : "无", unit.uid));
                return false;
            }
        }
        else {
            observingMismatchSinceTick.reset();
        }
    }
    return this->BaseKeepRecordCheck(unit, recordSucc);
}