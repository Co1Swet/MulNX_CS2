#include "HookSpotColor.hpp"
#include <tks/Core/Base/UI/UI.hpp>

void HookSpotColor::Menu() {
    MulNX::UI::Checkbox("让T方显示五种颜色", this->TColorMulti);
    MulNX::UI::Checkbox("让CT方显示五种颜色", this->CTColorMulti);
}

bool HookSpotColor::Init() {

    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](MulNX::Message& msg) {
        // 修改汇编分支进入着色
        auto Pos_CmpToSetColor = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Spot::Pos_CmpToSetColor);
        ins->hkPos_CmpToSetColor = MulNX::Hook::Create(Pos_CmpToSetColor.Data(), [](MulNX::Hook* hk, RegContext* ctx) {
            if (ins->TColorMulti.load(std::memory_order_acquire) || ins->CTColorMulti.load(std::memory_order_acquire))
                ctx->rbx = 0;
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_CmpToSetColor, "Pos_CmpToSetColor");

        // 让T显示五颜色
        auto Pos_CmpToSetTColor = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Spot::Pos_CmpToSetTColor);
        ins->hkPos_CmpToSetTColor = MulNX::Hook::Create(Pos_CmpToSetTColor.Data(), [](MulNX::Hook* hk, RegContext* ctx) {
            if (ins->TColorMulti.load(std::memory_order_acquire))
                ctx->rax = 2;
            return MulNX::Hook::Then::SkipAllAndContinue;
            }, true, { .callRawFirst = true }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_CmpToSetTColor, "Pos_CmpToSetTColor");

        // 让CT显示五颜色
        auto Pos_CmpToSetCTColor = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Spot::Pos_CmpToSetCTColor);
        ins->hkPos_CmpToSetCTColor = MulNX::Hook::Create(Pos_CmpToSetCTColor.Data(), [](MulNX::Hook* hk, RegContext* ctx) {
            if (ins->CTColorMulti.load(std::memory_order_acquire))
                ctx->rax = 3;
            return MulNX::Hook::Then::SkipAllAndContinue;
            }, true, { .callRawFirst = true }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_CmpToSetCTColor, "Pos_CmpToSetCTColor");
        });

    this->UIRegisterCallback("UI.HUDRadar", [](auto&&...) {return ins->Menu();});

    return true;
}