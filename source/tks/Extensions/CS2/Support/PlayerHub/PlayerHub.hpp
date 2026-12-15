#pragma once
#include <Intro/Intros.hpp>
#include <tks/Extensions/TimeLiner/TimeMixin.hpp>

class PlayerHub final :public CSModule<PlayerHub>, public TimeMixin<PlayerHub> {
    tks::UICoordinator* pUico = nullptr;
    
    bool Init()override;
    void Window(tks::UICoordinator* uico);
    void Menu(tks::UICoordinator* uico);
    void TimeRend(const TimeLiner* timeline, ImDrawList* dl)override;
};