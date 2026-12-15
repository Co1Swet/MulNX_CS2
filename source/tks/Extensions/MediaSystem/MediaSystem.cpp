#include "MediaSystem.hpp"
#include <tks/Framework/Base/UI/UI.hpp>

void MediaSystem::Window(tks::UICoordinator* uico) {
    auto w = tks::UI::RAIIWindow("音视频");
    if (!w || !w.ShouldDraw())return;

    uico->CallbackCall("UI.MediaSys"_hash, nullptr);
    if (ImGui::CollapsingHeader("录制控制")) {
        uico->CallbackCall("UI.MediaSys/Control"_hash, nullptr);
    }
}

bool MediaSystem::Init() {
    av::init();
    av::set_logging_level(AV_LOG_WARNING);
    this->LogSucc("FFmpeg 初始化成功");
    this->SendUIRoot(this->GetName(), [](auto uico, auto&&...) { ins->Window(uico); });
    return true;
}