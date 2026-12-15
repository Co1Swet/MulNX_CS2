#include "FlashRenderController.hpp"

void FlashRenderController::Menu() {
    if (!ImGui::CollapsingHeader("闪光效果控制"))return;
    MulNX::UI::Checkbox("闪光强度缩放覆盖", this->overrideOBOpacity);
    MulNX::UI::SliderFloat("闪光强度缩放系数", this->obOpacity, 0.0f, 1.0f);
    MulNX::UI::Checkbox("是否在HUD上执行闪光绘制", this->rendFlashUpHUD);
    MulNX::UI::Checkbox("是否在HUD下执行闪光绘制", this->rendFlashDownHUD);
}

bool FlashRenderController::Init() {
    this->SubscribeSync("Hook/Source2Client002::Inited", [](MulNX::Message& msg) {
        ins->OnClient();
        });

    this->UIRegisterCallback("UI.Vision", [](auto&&...) {return ins->Menu();});

    return true;
}
void FlashRenderController::OnClient() {
    auto up = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Flash::PosCallCmpDrawFlashUpHUD).Data();
    this->hkDrawUp = MulNX::Hook::Create(up + 11, [](MulNX::Hook* hk, RegContext* ctx) {
        if (ins->rendFlashUpHUD.load(std::memory_order_relaxed)) {
            ctx->rax = 0ULL;
        }
        else {
            ctx->rax = 1ULL;
        }
        return MulNX::Hook::Then::Continue;
        }, true) | value_or_throw;
    this->RegisterAttachHook(this->hkDrawUp, "PosCallCmpDrawFlashUpHUD");

    auto down = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Flash::PosCallCmpDrawFlashDownHUD).Data();
    this->hkDrawDown = MulNX::Hook::Create(down, [](MulNX::Hook* hk, RegContext* ctx) {
        if (ins->rendFlashDownHUD.load(std::memory_order_relaxed)) {
            ctx->rax = 1ULL;
        }
        else {
            ctx->rax = 0ULL;
        }
        return MulNX::Hook::Then::Continue;
        }, true) | value_or_throw;
    this->RegisterAttachHook(this->hkDrawDown, "PosCallCmpDrawFlashDownHUD");

    auto t = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Flash::PosGetOBOpacity).Data();
    this->hkPosGetOBOpacity = MulNX::Hook::Create(t, [](MulNX::Hook* hk, RegContext* ctx) {
        if (ins->overrideOBOpacity.load(std::memory_order_acquire)) {
            ctx->xmm0.m128_f32[0] = ins->obOpacity.load(std::memory_order_acquire);
        }
        return MulNX::Hook::Then::Continue;
        }, true) | value_or_throw;
    this->RegisterAttachHook(this->hkPosGetOBOpacity, "PosGetOBOpacity");
}