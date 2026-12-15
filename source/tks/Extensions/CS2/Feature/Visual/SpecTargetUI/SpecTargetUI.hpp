#pragma once
#include <Intro/Intros.hpp>
#include <tks/Extensions/TimeLiner/TimeMixin.hpp>

class SpecTargetUI final :public CSModule<SpecTargetUI>, public TimeMixin<SpecTargetUI> {
    tks::UICoordinator* pUico = nullptr;
    
    void Window(tks::UICoordinator* uico);
    void Menu(tks::UICoordinator* uico);
    void TimeRend(const TimeLiner* timeline, ImDrawList* dl)override;
    bool Init()override;
};