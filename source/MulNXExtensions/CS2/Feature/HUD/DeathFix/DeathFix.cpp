#include "DeathFix.hpp"
#include <Support/TimeController/TimeController.hpp>
#include <Mirror/CS2Hash/CS2Hash.hpp>

bool DeathFix::Init() {
    this->pClientPanorama = this->FindModule<ClientPanorama>();

    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [this](MulNX::Message& msg) {
        auto target = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Hud::DeathPanel::Pos_DeathPostProcess_GetPlayerPawn);
        this->hkPos_DeathPostProcess_GetPlayerPawn = MulNX::Hook::Create(target.Data(), [this](MulNX::Hook* hk, RegContext* ctx) {
            return this->OnPos_DeathPostProcess_GetPlayerPawn(ctx);
            }, true) | value_or_throw;
        this->RegisterAttachHook(this->hkPos_DeathPostProcess_GetPlayerPawn, "Pos_DeathPostProcess_GetPlayerPawn");

        auto target2 = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Hud::DeathPanel::Pos_FillInfo_GetPlayerPawn);
        this->hkPos_FillInfo_GetPlayerPawn = MulNX::Hook::Create(target2.Data(), [this](MulNX::Hook* hk, RegContext* ctx) {
            return this->OnPos_FillInfo_GetPlayerPawn(ctx);
            }, true) | value_or_throw;
        this->RegisterAttachHook(this->hkPos_FillInfo_GetPlayerPawn, "Pos_FillInfo_GetPlayerPawn");

        auto target3 = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Hud::DeathPanel::Pos_SetShow_GetPlayerPawn);
        this->hkPos_SetShow_GetPlayerPawn = MulNX::Hook::Create(target3.Data(), [this](MulNX::Hook* hk, RegContext* ctx) {
            return this->OnPos_SetShow_GetPlayerPawn(ctx);
            }, true) | value_or_throw;
        this->RegisterAttachHook(this->hkPos_SetShow_GetPlayerPawn, "Pos_SetShow_GetPlayerPawn");

        auto target4 = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Hud::DeathPanel::Pos_OnThink_GetPlayerPawn);
        this->hkPos_OnThink_GetPlayerPawn = MulNX::Hook::Create(target4.Data(), [this](MulNX::Hook* hk, RegContext* ctx) {
            return this->OnPos_OnThink_GetPlayerPawn(ctx);
            }, true) | value_or_throw;
        this->RegisterAttachHook(this->hkPos_OnThink_GetPlayerPawn, "Pos_OnThink_GetPlayerPawn");

        this->pDeathPanel_Show = (DeathPanel_Show_t)this->CS2->client.GetTextRegion()
            .FindRegion(CS2::Signatures::Hud::DeathPanel::Func_ShowDeathPanel).Data();
        auto target5 = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Hud::DeathPanel::Func_HideDeathPanel);
        this->hkDeathPanel_Hide_t = MulNX::Hook::Create(target5.Data(), [this](MulNX::Hook* hk, RegContext* ctx) {
            this->gameWantHideDeathPanel = true;
            return MulNX::Hook::Then::Return;
            }) | value_or_throw;
        this->RegisterAttachHook(this->hkDeathPanel_Hide_t, "Func_HideDeathPanel");
        });

    this->SubscribeSync("Hook/FireEventClientSide/player_death/Post", [this](MulNX::Message& msg) {
        auto&& [pEvent] = msg.Access<CS2::CGameEvent*>();
        this->OnPlayerDeath(pEvent);
        });
    this->SubscribeSync("Hook/CSMainLoop", [this](auto&&...) {
        this->OnMainLoop();
        });
    this->SubscribeSync("Hook/ClearForSee", [this](auto&&...) {
        this->gameWantHideDeathPanel = true;
        });

    return true;
}

MulNX::Hook::Then DeathFix::OnPos_DeathPostProcess_GetPlayerPawn(RegContext* ctx) {
    try {
        auto pOBing = this->CS2Entitys->TryGetObservingPawn();
        if (!pOBing)return MulNX::Hook::Then::Continue;
        auto health = MulNX::MRead(pOBing->m_iHealth());
        if (health > 0)return MulNX::Hook::Then::Continue;
        ctx->rax = (uint64_t)pOBing;
    }
    catch (const MulNX::Exception& e) {
        this->LogError(e);
    }
    return MulNX::Hook::Then::Continue;
}
MulNX::Hook::Then DeathFix::OnPos_FillInfo_GetPlayerPawn(RegContext* ctx) {
    try {
        auto pOBing = this->CS2Entitys->TryGetObservingPawn();
        if (!pOBing)return MulNX::Hook::Then::Continue;
        auto health = MulNX::MRead(pOBing->m_iHealth());
        if (health > 0)return MulNX::Hook::Then::Continue;
        ctx->rsi = (uint64_t)pOBing;
    }
    catch (const MulNX::Exception& e) {
        this->LogError(e);
    }
    return MulNX::Hook::Then::Continue;
}
MulNX::Hook::Then DeathFix::OnPos_SetShow_GetPlayerPawn(RegContext* ctx) {
    try {
        auto pOBing = this->CS2Entitys->TryGetObservingPawn();
        if (!pOBing)return MulNX::Hook::Then::Continue;
        ctx->rax = (uint64_t)pOBing;
    }
    catch (const MulNX::Exception& e) {
        this->LogError(e);
    }
    return MulNX::Hook::Then::Continue;
}
MulNX::Hook::Then DeathFix::OnPos_OnThink_GetPlayerPawn(RegContext* ctx) {
    try {
        auto pOBing = this->CS2Entitys->TryGetObservingPawn();
        if (!pOBing)return MulNX::Hook::Then::Continue;
        ctx->rax = (uint64_t)pOBing;
    }
    catch (const MulNX::Exception& e) {
        this->LogError(e);
    }
    return MulNX::Hook::Then::Continue;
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
        if (pOBing && MulNX::MRead(pOBing->m_iHealth()) <= 0)return false;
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
    if (!pOBing || MulNX::MRead(pOBing->m_iHealth()) > 0) {
        this->needShowAndTick = std::nullopt;
        return;
    }
    auto pDeathPanel = this->pClientPanorama->FindHudElement("CCSGO_HudDeathPanel");
    if (!pDeathPanel)return;
    this->pDeathPanel_Show(pDeathPanel - 32);
    this->needShowAndTick = std::nullopt;
}