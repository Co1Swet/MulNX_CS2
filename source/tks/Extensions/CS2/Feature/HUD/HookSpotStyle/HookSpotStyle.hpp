#pragma once
#include <Intro/Intros.hpp>

class HookSpotStyle final :public CSModule<HookSpotStyle> {
    std::unique_ptr<tks::Hook> hkPos_Spot_WriteMaybeEnumToChangeRadarPlayerDraw = nullptr;
    std::unique_ptr<tks::Hook> hkFunc_FinallyUpdatePlayerState = nullptr;

    TKSRelfBool(hideNumLabel, true);
    TKSRelfBool(transSpecLabel, true);
    TKSRelfBool(repairEnenyStyle, true);

    void Menu();
    bool Init()override;
};