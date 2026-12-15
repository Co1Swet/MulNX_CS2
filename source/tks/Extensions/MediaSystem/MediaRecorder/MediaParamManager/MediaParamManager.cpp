#include "MediaParamManager.hpp"
#include <tks/Framework/Base/UI/UI.hpp>

void MediaParamManager::Menu() {
    if (ImGui::CollapsingHeader("全局参数")) {
        tks::UI::SliderInt("宽度(0=原生)", this->width, 0, 20000);
        tks::UI::SliderInt("高度(0=原生)", this->height, 0, 10000);
        tks::UI::SliderInt("捕获帧率", this->targetFPS, 0, 10000);
        tks::UI::SliderInt("码率(bps)", this->bitrate, 1000, INT_MAX / 2);
        tks::UI::SliderInt("关键帧间隔", this->gopSize, 0, 120);
        if (this->gopSize < 0) this->gopSize = 0;
        tks::UI::SliderInt("B 帧数", this->maxBFrames, 0, 10);
        if (this->maxBFrames < 0) this->maxBFrames = 0;
    }
}

bool MediaParamManager::Init() {
    this->UIRegisterCallback("UI.MediaSys", [](auto&&...) {ins->Menu();});

    return true;
}