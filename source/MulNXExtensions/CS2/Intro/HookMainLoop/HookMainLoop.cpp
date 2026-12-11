#include "HookMainLoop.hpp"
#include <Intro/HookConsole/HookConsole.hpp>
#include <Support/TimeController/TimeController.hpp>

bool HookMainLoop::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/engine2.dll", [](MulNX::Message& msg) {
        auto Pos_Call_CInputService_ProcessCommands = ins->CS2->engine2.GetTextRegion().FindRegion(CS2::Signatures::Engine::Pos_Call_CInputService_ProcessCommands);
        ins->hkPos_Call_CInputService_ProcessCommands = MulNX::Hook::Create(Pos_Call_CInputService_ProcessCommands.Data(), [](MulNX::Hook* hk, RegContext* ctx) {
            ins->OnMainLoop();
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_Call_CInputService_ProcessCommands, "Pos_Call_CInputService_ProcessCommands");

        auto Pos_DemoSkipFinish = ins->CS2->engine2.GetTextRegion().FindRegion(CS2::Signatures::Engine::Pos_DemoSkipFinish).Data();
        ins->hkPos_DemoSkipFinish = MulNX::Hook::Create(Pos_DemoSkipFinish, [](MulNX::Hook* hk, RegContext* ctx) {
            ins->jmp = true;
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_DemoSkipFinish, "Pos_DemoSkipFinish");
        });

    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](auto&&...) {
        auto t = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Physics::Pos_PhysicsCreated).Data();
        ins->hkPos_PhysicsCreated = MulNX::Hook::Create(t, [](MulNX::Hook* hk, RegContext* ctx) {
            ins->PublishSync("Hook/Physics/Created"_hash);
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_PhysicsCreated, "Pos_PhysicsCreated");

        ins->hkFrameStage = MulNX::Hook::Create((uint8_t*)IVClass::Assume(ins->CS2->pSource2Client002)->GetVFuncPtr(36), [](MulNX::Hook* hk, RegContext* ctx) {
            return ins->OnFrameStage(hk, ctx);
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkFrameStage, "hkFrameStage");
        });

    this->SubscribeSync("Hook/RegisterConCommand", [](MulNX::Message& msg) {
        auto&& [pCmd] = msg.Access<CS2::Console::ConCommand*>();
        std::string_view name = pCmd->m_pszName;
        if (name != "quit")return;
        ins->hkQuit = MulNX::Hook::Create((uint8_t*)pCmd->pConCmdCallback, [](MulNX::Hook* hk, RegContext* ctx) {
            int result = MessageBoxW(NULL,
                L"要关闭游戏前，必须先关闭 MulNX。\n点击“确定”关闭 MulNX，之后可再次尝试关闭游戏。",
                L"MulNX 警告",
                MB_OKCANCEL | MB_ICONWARNING | MB_TOPMOST
                );
            if (result == IDOK) {
                ins->LogWarning(I18n("sys.shutdown_warning"));
                ins->PublishAsync("System/Stop"_hash);
            }
            ctx->rax = 0;
            return MulNX::Hook::Then::Return;
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkQuit, "Quit");
        });

    return true;
}

void HookMainLoop::OnMainLoop() {
    if (!this->pGlobalVars->SystemReady.load(std::memory_order_relaxed))return;
    this->PublishSync("Hook/CSMainLoop"_hash);
    if (!this->jmp)return;
    this->jmp = false;
    this->PublishSync("Hook/MainLoop/TickJumpDetected"_hash);
    this->PublishSync("Hook/ClearForSee"_hash);
}
MulNX::Hook::Then HookMainLoop::OnFrameStage(MulNX::Hook* hk, RegContext* ctx) {
    using Raw = __int64(*)(__int64 pSource2Client, int a2);
    auto& a2 = (int&)ctx->rdx;
    reinterpret_cast<Raw>(hk->pMaybeRawFunc)(ctx->rcx, a2);
    if (a2 == 7) {
        this->PublishSync("Hook/FrameStage/NetworkAnimationUpdate/Post"_hash);
    }
    return MulNX::Hook::Then::Return;
}