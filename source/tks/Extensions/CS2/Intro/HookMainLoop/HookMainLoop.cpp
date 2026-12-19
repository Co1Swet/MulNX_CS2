#include "HookMainLoop.hpp"
#include <Intro/HookConsole/HookConsole.hpp>
#include <Support/TimeController/TimeController.hpp>

static uint32_t schema = 0;

bool HookMainLoop::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/engine2.dll", [](tks::Message& msg) {
        auto Pos_Call_CInputService_ProcessCommands = ins->CS2->engine2.GetTextRegion().FindRegion(CS2::Signatures::Engine::Pos_Call_CInputService_ProcessCommands);
        ins->hkPos_Call_CInputService_ProcessCommands = tks::Hook::Create(Pos_Call_CInputService_ProcessCommands.Data(), [](tks::Hook* hk, RegContext* ctx) {
            ins->OnMainLoop();
            return tks::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_Call_CInputService_ProcessCommands, "Pos_Call_CInputService_ProcessCommands");

        auto Pos_DemoSkipFinish = ins->CS2->engine2.GetTextRegion().FindRegion(CS2::Signatures::Engine::Pos_DemoSkipFinish).Data();
        schema = *(uint32_t*)(Pos_DemoSkipFinish + 13);
        ins->hkPos_DemoSkipFinish = tks::Hook::Create(Pos_DemoSkipFinish, [](tks::Hook* hk, RegContext* ctx) {
            ins->OnJmp(ctx);
            return tks::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_DemoSkipFinish, "Pos_DemoSkipFinish");
        });

    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](auto&&...) {
        auto t = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Physics::Pos_PhysicsCreated).Data();
        ins->hkPos_PhysicsCreated = tks::Hook::Create(t, [](tks::Hook* hk, RegContext* ctx) {
            ins->PublishSync("Hook/Physics/Created"_hash);
            return tks::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_PhysicsCreated, "Pos_PhysicsCreated");

        ins->hkFrameStage = tks::Hook::Create((uint8_t*)IVClass::Assume(ins->CS2->pSource2Client002)->GetVFuncPtr(36), [](tks::Hook* hk, RegContext* ctx) {
            return ins->OnFrameStage(hk, ctx);
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkFrameStage, "hkFrameStage");
        });

    this->SubscribeSync("Hook/RegisterConCommand", [](tks::Message& msg) {
        auto&& [pCmd] = msg.Access<CS2::Console::ConCommand*>();
        std::string_view name = pCmd->m_pszName;
        if (name != "quit")return;
        ins->hkQuit = tks::Hook::Create((uint8_t*)pCmd->pConCmdCallback, [](tks::Hook* hk, RegContext* ctx) {
            int result = MessageBoxW(NULL,
                L"要关闭游戏前，必须先关闭 TakeSense。\n点击“确定”关闭 TakeSense，之后可再次尝试关闭游戏。",
                L"TakeSense 警告",
                MB_OKCANCEL | MB_ICONWARNING | MB_TOPMOST
                );
            if (result == IDOK) {
                ins->LogWarning(I18n("sys.shutdown_warning"));
                ins->PublishAsync("System/Stop"_hash);
            }
            ctx->rax = 0;
            return tks::Hook::Then::Return;
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkQuit, "Quit");
        });

    return true;
}
void HookMainLoop::OnJmp(RegContext* ctx) {
    auto target = *(int*)(ctx->rdi + schema);
    this->skipped = target;
}
void HookMainLoop::OnMainLoop() {
    if (!this->pGlobalVars->SystemReady.load(std::memory_order_relaxed))return;
    this->PublishSync("Hook/CSMainLoop"_hash);
    if (!this->skipped)return;
    
    this->PublishSync("Hook/MainLoop/TickSkipped"_hash);
    this->PublishSync("Hook/ClearForSee"_hash);

    auto msg = tks::Message("Demo/GotoTick/Complete"_hash);
    auto&& [tick] = msg.Access<int>();
    tick = *this->skipped;
    this->LogInfo(std::format("跳转到tick: {}", tick));
    this->PublishAsync(std::move(msg));

    this->skipped = std::nullopt;
}
tks::Hook::Then HookMainLoop::OnFrameStage(tks::Hook* hk, RegContext* ctx) {
    using Raw = __int64(*)(__int64 pSource2Client, int a2);
    auto& a2 = (int&)ctx->rdx;
    reinterpret_cast<Raw>(hk->pMaybeRawFunc)(ctx->rcx, a2);
    if (a2 == 7) {
        this->PublishSync("Hook/FrameStage/NetworkAnimationUpdate/Post"_hash);
    }
    return tks::Hook::Then::Return;
}