#pragma once
#include <tks/Framework/Framework.hpp>

class CS2BootLoader final : public tks::Module<CS2BootLoader> {
    class CS2HelperController* pHelperController = nullptr;

    MulReflStr(gamePath, "");
    MulReflStr(launchOptions, "-insecure -novid -allow_third_party_software -worldwide");

    bool LaunchAndInject()const;

    void Window(tks::UICoordinator* uico);
    void ProcessMsg(tks::Message& msg);
    bool Init()override;
};