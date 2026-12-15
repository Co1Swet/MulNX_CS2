#pragma once
#include <tks/Framework/Framework.hpp>

class SysController final :public tks::Module<SysController> {
    bool Init()override;
    void Window(tks::UICoordinator* uico);
    void ProcessMsg(tks::Message& Msg)override;
    void Main();
};