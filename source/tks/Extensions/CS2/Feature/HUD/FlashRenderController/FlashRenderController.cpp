#include "FlashRenderController.hpp"

void FlashRenderController::Menu() {
    if (!ImGui::CollapsingHeader("闪光效果控制"))return;
    tks::UI::Checkbox("闪光强度缩放覆盖", this->overrideOBOpacity);
    tks::UI::SliderFloat("闪光强度缩放系数", this->obOpacity, 0.0f, 1.0f);
    tks::UI::Checkbox("是否在HUD上执行闪光绘制", this->rendFlashUpHUD);
    tks::UI::Checkbox("是否在HUD下执行闪光绘制", this->rendFlashDownHUD);
}

bool FlashRenderController::Init() {
    this->SubscribeSync("Hook/Source2Client002::Inited", [](tks::Message& msg) {
        ins->OnClient();
        });

    this->UIRegisterCallback("UI.Vision", [](auto&&...) {return ins->Menu();});

    return true;
}
void FlashRenderController::OnClient() {
    auto up = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Flash::PosCallCmpDrawFlashUpHUD).Data();
    this->hkDrawUp = tks::Hook::Create(up + 11, [](tks::Hook* hk, RegContext* ctx) {
        if (ins->rendFlashUpHUD.load(std::memory_order_relaxed)) {
            ctx->rax = 0ULL;
        }
        else {
            ctx->rax = 1ULL;
        }
        return tks::Hook::Then::Continue;
        }, true) | value_or_throw;
    this->RegisterAttachHook(this->hkDrawUp, "PosCallCmpDrawFlashUpHUD");

    auto down = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Flash::PosCallCmpDrawFlashDownHUD).Data();
    this->hkDrawDown = tks::Hook::Create(down, [](tks::Hook* hk, RegContext* ctx) {
        if (ins->rendFlashDownHUD.load(std::memory_order_relaxed)) {
            ctx->rax = 1ULL;
        }
        else {
            ctx->rax = 0ULL;
        }
        return tks::Hook::Then::Continue;
        }, true) | value_or_throw;
    this->RegisterAttachHook(this->hkDrawDown, "PosCallCmpDrawFlashDownHUD");

    auto t = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Flash::PosGetOBOpacity).Data();
    this->hkPosGetOBOpacity = tks::Hook::Create(t, [](tks::Hook* hk, RegContext* ctx) {
        if (ins->overrideOBOpacity.load(std::memory_order_acquire)) {
            ctx->xmm0.m128_f32[0] = ins->obOpacity.load(std::memory_order_acquire);
        }
        return tks::Hook::Then::Continue;
        }, true) | value_or_throw;
    this->RegisterAttachHook(this->hkPosGetOBOpacity, "PosGetOBOpacity");
}