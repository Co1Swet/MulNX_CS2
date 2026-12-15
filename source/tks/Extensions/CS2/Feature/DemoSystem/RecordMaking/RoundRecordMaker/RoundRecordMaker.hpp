#pragma once
#include <Feature/DemoSystem/DemoSystem.hpp>

class RoundRecordMaker final :public DemModule<RoundRecordMaker> {
    class RecordTaskConfiger* pConfiger = nullptr;

    bool Init()override;
    void ProcessMsg(tks::Message& msg)override;
    void PublishRecordTask(Demo::Record::Task&& rTask)const;
    void MakeFullRoundTask(const std::string& kDir, const std::string& demoName,
        Steam64UID uid, size_t round);
};