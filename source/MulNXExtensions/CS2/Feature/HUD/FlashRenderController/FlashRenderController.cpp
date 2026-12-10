#include "FlashRenderController.hpp"
#include <MulNX/Base/UI/UI.hpp>
#include <Intro/HookConsole/HookConsole.hpp>

void FlashRenderController::Menu() {
    ImGui::SliderFloat("闪光绘制最大强度", this->r_spectator_flashbang_opacity, 0.0f, 1.0f);
    MulNX::UI::Checkbox("是否在HUD上执行闪光绘制", this->rendFlashUpHUD);
    MulNX::UI::Checkbox("是否在HUD下执行闪光绘制", this->rendFlashDownHUD);
}

bool FlashRenderController::Init() {
    this->SubscribeSync("Hook/Source2Client002::Inited", [](MulNX::Message& msg) {
        auto up = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Flash::PosCallCmpDrawFlashUpHUD).Data();
        ins->hkDrawUp = MulNX::Hook::Create(up + 11, [](MulNX::Hook* hk, RegContext* ctx) {
            if (ins->rendFlashUpHUD.load(std::memory_order_relaxed)) {
                ctx->rax = 0ULL;
            }
            else {
                ctx->rax = 1ULL;
            }
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkDrawUp, "PosCallCmpDrawFlashUpHUD");

        auto down = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Flash::PosCallCmpDrawFlashDownHUD).Data();
        ins->hkDrawDown = MulNX::Hook::Create(down, [](MulNX::Hook* hk, RegContext* ctx) {
            if (ins->rendFlashDownHUD.load(std::memory_order_relaxed)) {
                ctx->rax = 1ULL;
            }
            else {
                ctx->rax = 0ULL;
            }
            return MulNX::Hook::Then::SkipAllAndContinue;
            }, true, { .callRawFirst = true }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkDrawDown, "PosCallCmpDrawFlashDownHUD");

        ins->r_spectator_flashbang_opacity = ins->CS2Con->GetCVarByName("r_spectator_flashbang_opacity")->GetPtr<float>();
        });

    this->UIRegisterCallback("UI.2DVision", [](auto&&...) {return ins->Menu();});

    return true;
}