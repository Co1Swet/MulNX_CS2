#pragma once
#include <Feature/DemoSystem/DemoSystem.hpp>

class RecordTaskConfiger;
class RecordTaskMaker final :public DemModule<RecordTaskMaker> {
    RecordTaskConfiger* pConfiger = nullptr;

    bool showBekillEvent = true;
    std::shared_ptr<const Demo::Info> DemoChooseMenu(tks::UICoordinator* uico);
    void DemoMetaMenu(const Demo::Info& demoInfo);
    Steam64UID TeamPlayerMenu(const Demo::Info& demoInfo);
    void RoundPlayerMenu(const int& round, const Demo::Player& player, const Demo::Info& demoInfo);

    void Window(tks::UICoordinator* uico);
    bool Init()override;
};