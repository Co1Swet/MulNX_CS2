#pragma once
#include <Intro/Intros.hpp>
#include <tks/Extensions/MediaSystem/MediaModuleBase.hpp>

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
    void ProcessMsg(tks::Message& msg)override;

    tks::CoTask Main();

    tks::CoTask BasePrepare(const RecordUnit& unit, bool& ok)const;
    tks::CoTask BaseBegin(const RecordUnit& unit, bool& ok)const;
    bool BaseKeepRecordCheck(const RecordUnit& unit, bool& recordSucc)const;

    tks::CoTask CoSetOBTarget(bool& ok, Steam64UID target)const;
    tks::CoTask RecordPOVUnit(const RecordUnit& unit, bool& recordSucc)const;
    bool OnRecordingPlayer(const RecordUnit& unit, bool& recordSucc,
        std::optional<int>& observingMismatchSinceTick)const;
public:
    inline bool IsBusy()const { return this->busy.load(); }
};