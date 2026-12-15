#pragma once
#include <Intro/HookConsole/HookConsole.hpp>

class HookDemo final :public CSModule<HookDemo> {
    std::unique_ptr<tks::Hook> hkPlaydemo{};
    std::unique_ptr<tks::Hook> hkDemoGotoTick{};
    std::unique_ptr<tks::Hook> hkDemeTimescale{};
    tks::Hook::Then OnCmdPlayDemo(tks::Hook* hk, RegContext* ctx);
    void HookDemoGotoTick(CS2::Console::ConCommand* cmd);
    void BeforePlay(std::string_view rawArg);
    bool Init()override;
};