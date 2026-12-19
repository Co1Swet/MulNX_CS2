#pragma once
#include <Intro/CSModuleBase.hpp>
#include <Mirror/CSInventoryManager/CSInventoryManager.hpp>
#include <Mirror/ResponseSystemMgr/ResponseSystemMgr.hpp>
#include <Feature/Sound/HitSoundFix/HitSoundFix.hpp>

class ThrowableVoiceFix final :public CSModule<ThrowableVoiceFix> {
    CSInventoryManager* pCSInventoryManager = nullptr;
    ResponseSystemMgr* pResponseSystemMgr = nullptr;
    CS2::PlayEntitySound_t pPlayEntitySound = nullptr;

    std::unique_ptr<tks::Hook> hkPos_OnCMsgSosStartSoundEvent_AcquiredLock = nullptr;

    TKSRelfBool(enable, true);
    TKSRelfBool(hideRaw, true);

    void Menu();
    bool Init()override;
    void OnWeaponFire(CS2::CGameEvent* pEvent);
    tks::Hook::Then OnMsg(RegContext* ctx);
};