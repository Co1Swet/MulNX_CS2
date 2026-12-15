#pragma once
#include <Intro/Intros.hpp>

class HookSpotColor :public CSModule<HookSpotColor> {
    std::unique_ptr<tks::Hook>hkPos_CmpToSetColor = nullptr;
    std::unique_ptr<tks::Hook>hkPos_CmpToSetTColor = nullptr;
    std::unique_ptr<tks::Hook>hkPos_CmpToSetCTColor = nullptr;

    MulReflBool(TColorMulti, true);
    MulReflBool(CTColorMulti, true);

    void Menu();
    bool Init()override;
};