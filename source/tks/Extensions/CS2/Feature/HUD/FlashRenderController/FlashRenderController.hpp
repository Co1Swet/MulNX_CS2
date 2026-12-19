#pragma once
#include <Intro/Intros.hpp>

class FlashRenderController final :public CSModule<FlashRenderController> {
    std::unique_ptr<tks::Hook> hkDrawUp{};
    std::unique_ptr<tks::Hook> hkDrawDown{};
    std::unique_ptr<tks::Hook> hkPosGetOBOpacity{};
    TKSRelfBool(rendFlashUpHUD, true);
    TKSRelfBool(rendFlashDownHUD, false);
    TKSRelfBool(overrideOBOpacity, true);
    TKSRelfFloat(obOpacity, 1.0f);

    void Menu();
    bool Init()override;
    void OnClient();
};