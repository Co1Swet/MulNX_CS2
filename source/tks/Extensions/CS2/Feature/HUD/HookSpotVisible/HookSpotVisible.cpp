#include "HookSpotVisible.hpp"
#include <tks/Framework/Base/UI/UI.hpp>

void HookSpotVisible::Menu() {
    tks::UI::Checkbox("抑制全局显示", this->noAllVisible);
    tks::UI::Checkbox("强制雷达队友显示", this->forceTeammateDraw);
}

bool HookSpotVisible::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](tks::Message& msg) {
        // 修改绘制状态
        auto tPos_Spot_CmpToSetShow = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Spot::Pos_CmpToSetShow).Data();
        ins->hkPos_Spot_CmpToSetShow = tks::Hook::Create(tPos_Spot_CmpToSetShow, [](tks::Hook* hk, RegContext* ctx) {
            if (!ins->forceTeammateDraw.load(std::memory_order_acquire))return tks::Hook::Then::Continue;
            auto pPawn = (CS2::C_CSPlayerPawn*)ctx->r15;
            try {
                auto pOBing = ins->CS2Entitys->TryGetObservingPawn();
                if (!pOBing)return tks::Hook::Then::Continue;
                auto teamOBing = tks::MRead(pOBing->m_iTeamNum());
                auto team = tks::MRead(pPawn->m_iTeamNum());
                if (teamOBing == team)return tks::Hook::Then::JmpUserSettedTarget;
            }
            catch (tks::Exception& e) {
                ins->LogError(e);
            }
            return tks::Hook::Then::Continue;
            }, true, { .userJmpTarget = (uintptr_t)(tPos_Spot_CmpToSetShow + 10) }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_Spot_CmpToSetShow, "Pos_Spot_CmpToSetShow where r15 is C_CSPlayerPawn*");
        // 修改全局可见性
        auto tPos_SetAllVisible = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Spot::Pos_SetAllVisible).Data();
        ins->hkPos_SetAllVisible = tks::Hook::Create(tPos_SetAllVisible, [](tks::Hook* hk, RegContext* ctx) {
            if (ins->noAllVisible.load(std::memory_order_acquire))return tks::Hook::Then::SkipAllAndContinue;
            return tks::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_SetAllVisible, "Pos_SetAllVisible");
        });

    this->UIRegisterCallback("UI.HUDRadar", [](auto&&...) {return ins->Menu();});

    return true;
}