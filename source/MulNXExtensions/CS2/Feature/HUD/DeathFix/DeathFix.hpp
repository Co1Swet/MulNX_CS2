#pragma once
#include <Intro/Intros.hpp>
#include <Intro/HookGameEvents/HookGameEvents.hpp>
#include <Support/ClientPanorama/ClientPanorama.hpp>

class DeathFix final :public CSModule<DeathFix> {
    bool needUpdate = false;
    ClientPanorama* pClientPanorama = nullptr;
    std::unique_ptr<MulNX::Hook> hkPos_DeathPostProcess_GetPlayerPawn = nullptr;
    std::unique_ptr<MulNX::Hook> hkPos_FillInfo_GetPlayerPawn = nullptr;
    std::unique_ptr<MulNX::Hook> hkPos_SetShow_GetPlayerPawn = nullptr;
    std::unique_ptr<MulNX::Hook> hkPos_OnThink_GetPlayerPawn = nullptr;

    using DeathPanel_Show_t = void(*)(uintptr_t);
    DeathPanel_Show_t pDeathPanel_Show = nullptr;

    bool Init()override;

    MulNX::Hook::Then OnPos_DeathPostProcess_GetPlayerPawn(RegContext* ctx);
    MulNX::Hook::Then OnPos_FillInfo_GetPlayerPawn(RegContext* ctx);
    MulNX::Hook::Then OnPos_SetShow_GetPlayerPawn(RegContext* ctx);
    MulNX::Hook::Then OnPos_OnThink_GetPlayerPawn(RegContext* ctx);
    void OnPlayerDeath(CS2::CGameEvent* pEvent);
};