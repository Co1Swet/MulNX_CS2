#pragma once
#include <Intro/Intros.hpp>
#include <MulNXExtensions/TimeLiner/TimeMixin.hpp>

class PlayerHub final :public CSModule<PlayerHub>, public TimeMixin<PlayerHub> {
    MulNX::UICoordinator* pUico = nullptr;
    
    bool Init()override;
    void Window(MulNX::UICoordinator* uico);
    void Menu(MulNX::UICoordinator* uico);
    void TimeRend(const TimeLiner* timeline, ImDrawList* dl)override;
};