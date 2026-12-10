#include "HookHealthAmmoCenter.hpp"

void HookHealthAmmoCenter::Menu() {
    MulNX::UI::Checkbox("隐藏下方观战提示", this->hideHudSpecplayerRoot);
    MulNX::UI::Checkbox("展示下方一根线", this->show_Hud_HA__stroke);
}

bool HookHealthAmmoCenter::Init() {
    this->UIRegisterCallback("UI.2DVision", [](auto&&...) {
        ins->Menu();
        });

    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](MulNX::Message& msg) {
        auto t1 = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Hud::Pos_CheckFor_HudSpecplayerRoot__visible).Data();
        ins->hkPos_CheckFor_HudSpecplayerRoot__visible = MulNX::Hook::Create(t1, [](MulNX::Hook* hk, RegContext* ctx) {
            bool* show = std::bit_cast<bool*>(&ctx->rbx);
            *show = *show && !ins->hideHudSpecplayerRoot.load(std::memory_order_acquire);
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_CheckFor_HudSpecplayerRoot__visible, "Pos_CheckFor_HudSpecplayerRoot__visible where rbx is bHudSpecplayerRootIsVisible");

        auto t2 = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Hud::Pos_CheckFor_HUD__spectating_target).Data();
        ins->hkPos_CheckFor_HUD__spectating_target = MulNX::Hook::Create(t2, [](MulNX::Hook* hk, RegContext* ctx) {
            ctx->rdx = !ins->show_Hud_HA__stroke;
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_CheckFor_HUD__spectating_target, "Pos_CheckFor_HUD__spectating_target where rdx is bNeedSet_HUD__spectating_target (Hide .hud-HA__stroke)");

        });

    return true;
}