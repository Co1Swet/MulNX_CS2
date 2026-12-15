#pragma once
#include <Intro/Intros.hpp>

class GlowController final :public CSModule<GlowController> {
    std::unique_ptr<tks::Hook> hkSetGlowColor = nullptr;
    std::unordered_map<Steam64UID, uint32_t>playerColors;
    std::atomic<std::optional<uint32_t>>TColor;
    std::atomic<std::optional<uint32_t>>CTColor;

    static_assert(std::atomic<std::optional<uint32_t>>::is_always_lock_free, "This type is not always lock-free");

    MulReflBool(disableGlow, true);
    
    bool Init()override;
    void ProcessMsg(tks::Message& Msg)override;
    void HubPlayer(tks::Message* umsg);
    void HubTeam(tks::Message* umsg);

    void HandleSetGlowColor(CS2::CGlowProperty* pGlowProperty, uint32_t* color);
};