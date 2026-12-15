#include "BombSpotController.hpp"
#include <tks/Core/Base/UI/UI.hpp>

void BombSpotController::Menu() {
    MulNX::UI::Checkbox("当观战CT时强制渲染C4为红色", this->forceBombRedWhenSpecCT);
}

bool BombSpotController::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](MulNX::Message& msg) {
        // 修改雷包颜色
        auto Pos_Spot_WriteBombState = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Spot::Pos_WriteBombState);
        ins->hkPos_Spot_WriteBombState = MulNX::Hook::Create(Pos_Spot_WriteBombState.Data(), [](MulNX::Hook* hk, RegContext* ctx) {
            if (!ins->forceBombRedWhenSpecCT.load(std::memory_order_acquire))return MulNX::Hook::Then::Continue;
            auto pOBing = ins->CS2Entitys->TryGetObservingPawn();
            if (!pOBing)return MulNX::Hook::Then::Continue;
            try {
                if (MulNX::MRead(pOBing->m_iTeamNum()) == CS2::ui8TeamNum::CT) {
                    *(int*)ctx->rdx = IM_COL32(255, 0, 0, 255);// -16776961 red
                }
            }
            catch (MulNX::Exception& e) {
                ins->LogError(e);
            }
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_Spot_WriteBombState, "Pos_Spot_WriteBombState where rdx is BombColor*");

        auto Pos_CallGetPawnMaybeSetAllHUD = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Spot::Pos_CallGetPawnMaybeSetAllHUD).Data();
        ins->hkPos_CallGetPawnMaybeSetAllHUD = MulNX::Hook::Create(Pos_CallGetPawnMaybeSetAllHUD, [](MulNX::Hook* hk, RegContext* ctx) {
            auto pOBing = ins->CS2Entitys->TryGetObservingPawn();
            auto pRet = (CS2::C_BaseEntity*)ctx->rax;
            if (pOBing)ctx->rax = (uint64_t)pOBing;
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_CallGetPawnMaybeSetAllHUD, "Pos_CallGetPawnMaybeSetAllHUD");
        });
        
    this->UIRegisterCallback("UI.HUDRadar", [](auto&&...) {return ins->Menu();});

    return true;
}