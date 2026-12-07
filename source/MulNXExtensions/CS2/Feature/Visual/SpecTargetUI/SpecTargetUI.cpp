#include "SpecTargetUI.hpp"
#include <MulNX/Base/UI/UI.hpp>

void SpecTargetUI::Window(MulNX::UICoordinator* uico) {
    auto w = MulNX::UI::RAIIWindow("观战信息");
    if (!w || !w.ShouldDraw())return;
    try {
        this->Menu(uico);
    }
    catch (const std::exception& e) {
        this->LogWarning(e.what());
    }
}

void SpecTargetUI::Menu(MulNX::UICoordinator* uico) {
    auto pOBing = this->CS2Entitys->TryGetObservingPawn();
    if (!pOBing) {
        ImGui::Text("当前未观战任何玩家");
        return;
    }

    auto pCon = this->CS2Entitys
        ->GetBaseEntityFromHandle(MulNX::MRead(pOBing->m_hController()))
        ->As<CS2::CCSPlayerController>();
    if (!pCon)return;

    auto playerName = MulNX::Memory::ReadString(pCon->m_iszPlayerName()).value_or("读取失败");
    auto uid = MulNX::MRead(pCon->m_steamID());

    ImGui::TextUnformatted(std::format("当前正在观战玩家： {}", playerName).c_str());
    ImGui::TextUnformatted(std::format("玩家64位Steam uid： {}", uid).c_str());

    MulNX::Message msg;
    auto&& [ruid] = msg.Access<Steam64UID>();
    ruid = uid;
    uico->CallbackCall("UI.Player.Info"_hash, &msg);
}

void SpecTargetUI::TimeRend(const TimeLiner*, ImDrawList*) {
    std::string playerName = "无";
    if (auto* pOBing = this->CS2Entitys->TryGetObservingPawn()) {
        auto* pController = this->CS2Entitys
            ->GetBaseEntityFromHandle(MulNX::MRead(pOBing->m_hController()))
            ->As<CS2::CCSPlayerController>();
            if (pController) {
            playerName = MulNX::Memory::ReadString(pController->m_iszPlayerName())
                .value_or("读取失败");
        }
        else {
            playerName = "读取失败";
        }
    }

    ImGui::SameLine();
    if (ImGui::Button(std::format("当前观战：{}###SpecTargetUI", playerName).c_str())) {
        ImGui::OpenPopup("##SpecTargetUITimelinePopup");
    }

    if (ImGui::BeginPopup("##SpecTargetUITimelinePopup")) {
        try {
            this->Menu(this->pUico);
        }
        catch (const std::exception& e) {
            this->LogWarning(e.what());
        }
        ImGui::EndPopup();
    }
}

bool SpecTargetUI::Init() {
    this->pUico = this->FindModule<MulNX::UICoordinator>();
    this->SendUIRoot(this->GetName(), [this](auto uico, auto&&...) {
        try {
            this->Window(uico);
        }
        catch (const std::exception& e) {
            this->LogWarning(e.what());
        }
        });

    return true;
}