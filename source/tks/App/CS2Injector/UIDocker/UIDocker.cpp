#include "UIDocker.hpp"
#include <tks/Core/Base/UI/UI.hpp>

bool UIDocker::Init() {
    this->SendUIRoot("MainDraw", [](auto uico, auto&&...) {ins->MainDraw(uico);});
    return true;
}

void UIDocker::MainDraw(MulNX::UICoordinator* uico) {
    ImGui::Begin(I18n("ui.main").c_str());
    ImGui::TextUnformatted(I18n("homepage").c_str());
    ImGui::End();
}