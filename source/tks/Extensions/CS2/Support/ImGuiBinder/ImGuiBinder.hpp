#pragma once
#include <Intro/Intros.hpp>
#include <tks/Extensions/GraphicsManager/GraphicsManager.hpp>

class ImGuiBinder final :public CSModule<ImGuiBinder> {
    MulNX::UISystem* pUISystem = nullptr;
    MulNX::GraphicsManager* pGraphicsManager = nullptr;
    bool Init()override;
    void ImGuiInit();
};