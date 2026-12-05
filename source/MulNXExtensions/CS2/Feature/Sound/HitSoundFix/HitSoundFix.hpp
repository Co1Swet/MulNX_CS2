#pragma once
#include <Intro/Intros.hpp>
#include <Intro/HookGameEvents/HookGameEvents.hpp>

class HitSoundFix final :public CSModule<HitSoundFix> {
    using EmitHurtFeedbackSound_t = void(*)(CS2::C_CSPlayerPawn* pSourcePawn, CS2::C_CSPlayerPawn* pListenerPawn, const char* soundName);
    
    void HandleOnPlayerHurt(CS2::CGameEvent* event);
    void HandleOnPlayerDeath(CS2::CGameEvent* event);
    bool Init()override;
public:
    EmitHurtFeedbackSound_t EmitHurtFeedbackSound = nullptr;
};