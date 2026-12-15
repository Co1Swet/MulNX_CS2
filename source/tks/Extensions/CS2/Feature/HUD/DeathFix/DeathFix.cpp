#include "DeathFix.hpp"
#include <Support/TimeController/TimeController.hpp>
#include <Mirror/CS2Hash/CS2Hash.hpp>

bool DeathFix::Init() {
    this->pClientPanorama = this->FindModule<ClientPanorama>();

    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](tks::Message& msg) {
        auto target = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Hud::DeathPanel::Pos_DeathPostProcess_GetPlayerPawn);
        ins->hkPos_DeathPostProcess_GetPlayerPawn = tks::Hook::Create(target.Data(), [](tks::Hook* hk, RegContext* ctx) {
            return ins->OnPos_DeathPostProcess_GetPlayerPawn(ctx);
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_DeathPostProcess_GetPlayerPawn, "Pos_DeathPostProcess_GetPlayerPawn");

        auto target2 = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Hud::DeathPanel::Pos_FillInfo_GetPlayerPawn);
        ins->hkPos_FillInfo_GetPlayerPawn = tks::Hook::Create(target2.Data(), [](tks::Hook* hk, RegContext* ctx) {
            return ins->OnPos_FillInfo_GetPlayerPawn(ctx);
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_FillInfo_GetPlayerPawn, "Pos_FillInfo_GetPlayerPawn");

        auto target3 = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Hud::DeathPanel::Pos_SetShow_GetPlayerPawn);
        ins->hkPos_SetShow_GetPlayerPawn = tks::Hook::Create(target3.Data(), [](tks::Hook* hk, RegContext* ctx) {
            return ins->OnPos_SetShow_GetPlayerPawn(ctx);
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_SetShow_GetPlayerPawn, "Pos_SetShow_GetPlayerPawn");

        auto target4 = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Hud::DeathPanel::Pos_OnThink_GetPlayerPawn);
        ins->hkPos_OnThink_GetPlayerPawn = tks::Hook::Create(target4.Data(), [](tks::Hook* hk, RegContext* ctx) {
            return ins->OnPos_OnThink_GetPlayerPawn(ctx);
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_OnThink_GetPlayerPawn, "Pos_OnThink_GetPlayerPawn");

        ins->pDeathPanel_Show = (DeathPanel_Show_t)ins->CS2->client.GetTextRegion()
            .FindRegion(CS2::Signatures::Hud::DeathPanel::Func_ShowDeathPanel).Data();
        auto target5 = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Hud::DeathPanel::Func_HideDeathPanel);
        ins->hkDeathPanel_Hide_t = tks::Hook::Create(target5.Data(), [](tks::Hook* hk, RegContext* ctx) {
            ins->gameWantHideDeathPanel = true;
            return tks::Hook::Then::Return;
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkDeathPanel_Hide_t, "Func_HideDeathPanel");
        });

    this->SubscribeSync("Hook/FireEventClientSide/player_death/Post", [](tks::Message& msg) {
        auto&& [pEvent] = msg.Access<CS2::CGameEvent*>();
        ins->OnPlayerDeath(pEvent);
        });
    this->SubscribeSync("Hook/CSMainLoop", [](auto&&...) {
        ins->OnMainLoop();
        });
    this->SubscribeSync("Hook/ClearForSee", [](auto&&...) {
        ins->gameWantHideDeathPanel = true;
        });

    return true;
}

tks::Hook::Then DeathFix::OnPos_DeathPostProcess_GetPlayerPawn(RegContext* ctx) {
    try {
        auto pOBing = this->CS2Entitys->TryGetObservingPawn();
        if (!pOBing)return tks::Hook::Then::Continue;
        auto health = tks::MRead(pOBing->m_iHealth());
        if (health > 0)return tks::Hook::Then::Continue;
        ctx->rax = (uint64_t)pOBing;
    }
    catch (const tks::Exception& e) {
        this->LogError(e);
    }
    return tks::Hook::Then::Continue;
}
tks::Hook::Then DeathFix::OnPos_FillInfo_GetPlayerPawn(RegContext* ctx) {
    try {
        auto pOBing = this->CS2Entitys->TryGetObservingPawn();
        if (!pOBing)return tks::Hook::Then::Continue;
        auto health = tks::MRead(pOBing->m_iHealth());
        if (health > 0)return tks::Hook::Then::Continue;
        ctx->rsi = (uint64_t)pOBing;
    }
    catch (const tks::Exception& e) {
        this->LogError(e);
    }
    return tks::Hook::Then::Continue;
}
tks::Hook::Then DeathFix::OnPos_SetShow_GetPlayerPawn(RegContext* ctx) {
    try {
        auto pOBing = this->CS2Entitys->TryGetObservingPawn();
        if (!pOBing)return tks::Hook::Then::Continue;
        ctx->rax = (uint64_t)pOBing;
    }
    catch (const tks::Exception& e) {
        this->LogError(e);
    }
    return tks::Hook::Then::Continue;
}
tks::Hook::Then DeathFix::OnPos_OnThink_GetPlayerPawn(RegContext* ctx) {
    try {
        auto pOBing = this->CS2Entitys->TryGetObservingPawn();
        if (!pOBing)return tks::Hook::Then::Continue;
        ctx->rax = (uint64_t)pOBing;
    }
    catch (const tks::Exception& e) {
        this->LogError(e);
    }
    return tks::Hook::Then::Continue;
}
void DeathFix::OnPlayerDeath(CS2::CGameEvent* pEvent) {
    static CS2::CKV3MemberName userid{ this->CS2Hashs->userid, -1, nullptr };
    auto pPawn = pEvent->GetPlayerPawn(userid);
    auto pOBing = this->CS2Entitys->TryGetObservingPawn();
    if (pPawn != pOBing)return;
    this->needShowAndTick = this->CS2Time->GetDemoTick();
}
void DeathFix::OnMainLoop() {
    auto checkHide = [&]()->bool {
        if (!this->gameWantHideDeathPanel)return false;
        auto pOBing = this->CS2Entitys->TryGetObservingPawn();
        if (pOBing && tks::MRead(pOBing->m_iHealth()) <= 0)return false;
        auto pDeathPanel = this->pClientPanorama->FindHudElement("CCSGO_HudDeathPanel");
        if (!pDeathPanel)return false;
        this->needShowAndTick = std::nullopt;
        this->gameWantHideDeathPanel = false;
        reinterpret_cast<DeathPanel_Hide_t>(this->hkDeathPanel_Hide_t->pMaybeRawFunc)(pDeathPanel - 32);
        return true;
        };

    if (checkHide())return;

    if (!this->needShowAndTick)return;
    if (std::abs(this->CS2Time->GetDemoTick() - this->needShowAndTick.value()) > 3) {
        this->needShowAndTick = std::nullopt;
        return;
    }
    auto pOBing = this->CS2Entitys->TryGetObservingPawn();
    if (!pOBing || tks::MRead(pOBing->m_iHealth()) > 0) {
        this->needShowAndTick = std::nullopt;
        return;
    }
    auto pDeathPanel = this->pClientPanorama->FindHudElement("CCSGO_HudDeathPanel");
    if (!pDeathPanel)return;
    this->pDeathPanel_Show(pDeathPanel - 32);
    this->needShowAndTick = std::nullopt;
}