#pragma once
#include <tks/Extensions/MediaSystem/MediaModuleBase.hpp>

class MediaSystem final :public tks::Module<MediaSystem> {
    void Window(tks::UICoordinator* uico);
    bool Init()override;
};