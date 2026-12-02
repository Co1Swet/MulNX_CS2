#pragma once
#include <Intro/Intros.hpp>
#include <MulNXExtensions/MediaSystem/MediaModuleBase.hpp>

class RecordingScheduler final :public CSModule<RecordingScheduler>, public MediaModuleMixin<RecordingScheduler> {
    class RecordUnit {
    public:
        int startTick{};
        int endTick{};
        Steam64UID uid{};
        fs::path outputDir{};
        std::string fileNameNoExt{};
        std::string campath{};
    };

    std::queue<RecordUnit> recordQueue{};
    mutable std::atomic<bool> forceStop{ false };
    mutable std::atomic<bool> busy{ false };

    bool Init()override;
    void ProcessMsg(MulNX::Message& msg)override;

    MulNX::CoTask Main();

    MulNX::CoTask BasePrepare(const RecordUnit& unit, bool& ok)const;
    MulNX::CoTask BaseBegin(const RecordUnit& unit, bool& ok)const;
    bool BaseKeepRecordCheck(const RecordUnit& unit, bool& recordSucc)const;

    MulNX::CoTask CoSetOBTarget(bool& ok, Steam64UID target)const;
    MulNX::CoTask RecordPOVUnit(const RecordUnit& unit, bool& recordSucc)const;
    bool OnRecordingPlayer(const RecordUnit& unit, bool& recordSucc,
        std::optional<int>& observingMismatchSinceTick)const;
public:
    inline bool IsBusy()const { return this->busy.load(); }
};