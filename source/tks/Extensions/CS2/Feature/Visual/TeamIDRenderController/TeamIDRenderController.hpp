#pragma once
#include <Intro/Intros.hpp>

class TeamIDRenderController final : public CSModule<TeamIDRenderController> {
    std::unique_ptr<tks::Hook> hkPosTeamID_CmpForHide = nullptr;
    MulReflBool(hideEnemyTeamID, true);
    tks::Hook::Then HandleForShowTeamID(CS2::C_CSPlayerPawn* pCSPlayerPawn);

    void Menu();
    bool Init()override;
    void ProcessMsg(tks::Message& msg)override;
};