#pragma once
#include <Intro/Intros.hpp>
#include <MulNXExtensions/TimeLiner/TimeMixin.hpp>

class SpecTargetUI final :public CSModule<SpecTargetUI>, public TimeMixin<SpecTargetUI> {
    MulNX::UICoordinator* pUico = nullptr;
    
    void Window(MulNX::UICoordinator* uico);
    void Menu(MulNX::UICoordinator* uico);
    void TimeRend(const TimeLiner* timeline, ImDrawList* dl)override;
    bool Init()override;
};