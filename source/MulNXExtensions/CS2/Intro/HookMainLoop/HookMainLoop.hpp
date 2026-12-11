#pragma once
#include <Intro/CSModuleBase.hpp>

class HookMainLoop final :public CSModule<HookMainLoop> {
    std::unique_ptr<MulNX::Hook> hkPos_Call_CInputService_ProcessCommands = nullptr;
    std::unique_ptr<MulNX::Hook> hkFrameStage = nullptr;
    std::unique_ptr<MulNX::Hook> hkPos_DemoSkipFinish = nullptr;
    std::unique_ptr<MulNX::Hook> hkPos_PhysicsCreated = nullptr;
    std::unique_ptr<MulNX::Hook> hkQuit = nullptr;
    bool jmp = false;
    void OnMainLoop();
    MulNX::Hook::Then OnFrameStage(MulNX::Hook* hk, RegContext* ctx);

    bool Init()override;
};