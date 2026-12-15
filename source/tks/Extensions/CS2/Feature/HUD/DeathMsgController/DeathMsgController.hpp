#pragma once
#include <Intro/CSModuleBase.hpp>
#include <Intro/HookGameEvents/HookGameEvents.hpp>
#include <unordered_set>

class DeathMsgController final :public CSModule<DeathMsgController> {
    using HudDeathNotice_HandlePlayerDeath_t = char*(*)(uintptr_t hudThis, uintptr_t event);
    std::unique_ptr<MulNX::Hook> hkHudDeathNotice_HandlePlayerDeath = nullptr;
    HudDeathNotice_HandlePlayerDeath_t pRawHudDeathNotice_HandlePlayerDeath = nullptr;

    MulReflFloat(fLifeTimeOverride, -1.0f);
    MulReflBool(bOverrideLifeTime, false);
    MulReflFloat(fLifeTimeModOverride, -1.0f);
    MulReflBool(bOverrideLifeTimeMod, false);

    // ---------- 击杀信息过滤（白名单） ----------
    MulReflBool(bFilterEnabled, false);
    MulReflBool(bMatchAttacker, true);
    MulReflBool(bMatchVictim, false);
    MulReflBool(bMatchAssister, false);
    std::unordered_set<Steam64UID> whitelist;
    
    void Menu();
    void HubPlayer(MulNX::Message* umsg);
    bool Init();
    void ProcessMsg(MulNX::Message& msg)override;
    bool ShouldShow(CS2::CGameEvent* pEvent);
    MulNX::Hook::Then OnPlayerDeath(RegContext* ctx);
};
