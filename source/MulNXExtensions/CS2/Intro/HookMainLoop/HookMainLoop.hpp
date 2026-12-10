#pragma once
#include <Intro/CSModuleBase.hpp>

class HookMainLoop final :public CSModule<HookMainLoop> {
    std::unique_ptr<MulNX::Hook> hkPos_Call_CInputService_ProcessCommands = nullptr;
    std::unique_ptr<MulNX::Hook> hkPos_DemoSkipFinish = nullptr;
    std::unique_ptr<MulNX::Hook> hkPos_PhysicsCreated = nullptr;
    std::unique_ptr<MulNX::Hook> hkQuit = nullptr;
    bool jmp = false;
    void OnMainLoop();

    bool Init()override;
};