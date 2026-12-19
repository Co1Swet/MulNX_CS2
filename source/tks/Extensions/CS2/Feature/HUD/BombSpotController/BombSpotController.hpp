#pragma once
#include <Intro/Intros.hpp>

class BombSpotController :public CSModule<BombSpotController> {
    std::unique_ptr<tks::Hook> hkPos_Spot_WriteBombState = nullptr;
    std::unique_ptr<tks::Hook> hkPos_CallGetPawnMaybeSetAllHUD = nullptr;
    TKSRelfBool(forceBombRedWhenSpecCT, true);
    void Menu();
    bool Init()override;
};