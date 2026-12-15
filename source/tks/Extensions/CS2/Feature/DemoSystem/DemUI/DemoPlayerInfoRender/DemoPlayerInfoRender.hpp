#pragma once
#include <Feature/DemoSystem/DemoSystem.hpp>

class DemoPlayerInfoRender final :public DemModule<DemoPlayerInfoRender> {
    std::map<Steam64UID, std::string>crosshairShareCodes;

    void Menu(tks::Message* umsg);
    void ProcessMsg(tks::Message& msg)override;
    bool Init()override;
};