#pragma once
#include <Intro/Intros.hpp>
#include <Intro/HookGameEvents/HookGameEvents.hpp>

namespace CS2 {
    using PlayEntitySound_t = void(*)(CS2::C_CSPlayerPawn* pSourcePawn, CS2::C_CSPlayerPawn* pListenerPawn, const char* soundName);
}

class HitSoundFix final :public CSModule<HitSoundFix> {
    void HandleOnPlayerHurt(CS2::CGameEvent* event);
    void HandleOnPlayerDeath(CS2::CGameEvent* event);
    bool Init()override;
public:
    CS2::PlayEntitySound_t pPlayEntitySound = nullptr;
};