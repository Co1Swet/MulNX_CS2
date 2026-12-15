#pragma once
#include <tks/Framework/Framework.hpp>

class UIDocker final :public tks::Module<UIDocker> {
    bool Init();
    void MainDraw(tks::UICoordinator* uico);
};