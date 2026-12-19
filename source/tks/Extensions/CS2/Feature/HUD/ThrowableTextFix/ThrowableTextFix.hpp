#pragma once
#include <Intro/CSModuleBase.hpp>
#include <Intro/HookGameEvents/HookGameEvents.hpp>

class ThrowableTextFix final :public CSModule<ThrowableTextFix> {
    using EmitRadioMsgParams_t = void(*)(void*, void*);
    EmitRadioMsgParams_t pEmitRadioMsgParams = nullptr;

    TKSRelfBool(enable, true);

    void Menu();
    bool Init()override;
    void OnWeaponFire(CS2::CGameEvent* pEvent);
};