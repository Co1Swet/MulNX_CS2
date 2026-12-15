#pragma once
#include <Intro/Intros.hpp>
#include <tks/Extensions/GraphicsManager/GraphicsManager.hpp>

class ImGuiBinder final :public CSModule<ImGuiBinder> {
    tks::UISystem* pUISystem = nullptr;
    tks::GraphicsManager* pGraphicsManager = nullptr;
    bool Init()override;
    void ImGuiInit();
};