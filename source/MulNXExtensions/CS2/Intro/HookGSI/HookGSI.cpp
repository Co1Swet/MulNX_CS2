#include "HookGSI.hpp"
#include <Intro/HookView/HookView.hpp>

bool HookGSI::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](MulNX::Message& msg) {
        auto target = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::GSI::Pos_GSI_ID_ForSpecTarget_call_GetOBingPawn).Data();
        ins->hkPos_GSI_ForSpecTarget_call_GetOBingPawn = MulNX::Hook::Create(target, [](MulNX::Hook* hk, RegContext* ctx) {
            if (ins->CS2View->GetCameraLeavePlayerState()) {
                ctx->rax = 0;
            }
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_GSI_ForSpecTarget_call_GetOBingPawn, "Pos_GSI_ForSpecTarget_call_GetOBingPawn");
        });

    return true;
}