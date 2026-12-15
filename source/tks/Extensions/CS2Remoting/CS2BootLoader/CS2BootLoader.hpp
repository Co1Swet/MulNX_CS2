#pragma once
#include <tks/Core/MulNX.hpp>

class CS2BootLoader final : public MulNX::Module<CS2BootLoader> {
    class CS2HelperController* pHelperController = nullptr;

    MulReflStr(gamePath, "");
    MulReflStr(launchOptions, "-insecure -novid -allow_third_party_software -worldwide");

    bool LaunchAndInject()const;

    void Window(MulNX::UICoordinator* uico);
    void ProcessMsg(MulNX::Message& msg);
    bool Init()override;
};