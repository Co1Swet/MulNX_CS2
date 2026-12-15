#pragma once
#include <Intro/Intros.hpp>

class PlayProtect final : public CSModule<PlayProtect> {
    std::unique_ptr<tks::Hook> hkCCSGO_EndOfMatch_Activate = nullptr;
    std::unique_ptr<tks::Hook> hkPos_CDemoPlayer_InternalReadPacket_CheckFlag_DemoPauseAtEnd = nullptr;

    MulReflBool(preventEndOfMatch, true);
    MulReflBool(forceDemoPauseAtEnd, true);

    void Menu();
    bool Init()override;
};