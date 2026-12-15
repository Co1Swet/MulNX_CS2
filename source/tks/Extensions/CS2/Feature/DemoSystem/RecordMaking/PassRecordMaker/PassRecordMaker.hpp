#pragma once
#include <Feature/DemoSystem/DemoSystem.hpp>

class PassRecordMaker final :public DemModule<PassRecordMaker> {
    class AutoRecordRule* pAutoRecordRule = nullptr;

    
    tks::CoTask AsyncWaitInfo(bool& succ, const std::string& key, const std::string& demoName);
    tks::CoTask EnsureMake(std::string key, std::string demoName,
        std::optional<Steam64UID> localSteamUID = std::nullopt);
    tks::CoTask OnUID(Steam64UID uid);

    bool Init()override;
    void ProcessMsg(tks::Message& msg)override;
};