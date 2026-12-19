#pragma once
#include <Intro/CSModuleBase.hpp>

class HookMainLoop final :public CSModule<HookMainLoop> {
    std::unique_ptr<tks::Hook> hkPos_Call_CInputService_ProcessCommands = nullptr;
    std::unique_ptr<tks::Hook> hkFrameStage = nullptr;
    std::unique_ptr<tks::Hook> hkPos_DemoSkipFinish = nullptr;
    std::unique_ptr<tks::Hook> hkPos_PhysicsCreated = nullptr;
    std::unique_ptr<tks::Hook> hkQuit = nullptr;
    std::optional<int> skipped = std::nullopt;
    void OnJmp(RegContext* ctx);
    void OnMainLoop();
    tks::Hook::Then OnFrameStage(tks::Hook* hk, RegContext* ctx);

    bool Init()override;
};