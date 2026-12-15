#include "SpecTargetUI.hpp"
#include <tks/Framework/Base/UI/UI.hpp>

void SpecTargetUI::Window(tks::UICoordinator* uico) {
    auto w = tks::UI::RAIIWindow("观战信息");
    if (!w || !w.ShouldDraw())return;
    try {
        this->Menu(uico);
    }
    catch (const std::exception& e) {
        this->LogWarning(e.what());
    }
}

void SpecTargetUI::Menu(tks::UICoordinator* uico) {
    auto pOBing = this->CS2Entitys->TryGetObservingPawn();
    if (!pOBing) {
        ImGui::Text("当前未观战任何玩家");
        return;
    }

    auto pCon = this->CS2Entitys
        ->GetBaseEntityFromHandle(tks::MRead(pOBing->m_hController()))
        ->As<CS2::CCSPlayerController>();
    if (!pCon)return;

    auto playerName = tks::Memory::ReadString(pCon->m_iszPlayerName()).value_or("读取失败");
    auto uid = tks::MRead(pCon->m_steamID());

    ImGui::TextUnformatted(std::format("当前正在观战玩家： {}", playerName).c_str());
    ImGui::TextUnformatted(std::format("玩家64位Steam uid： {}", uid).c_str());

    tks::Message msg;
    auto&& [ruid] = msg.Access<Steam64UID>();
    ruid = uid;
    uico->CallbackCall("UI.Player.Info"_hash, &msg);
}

void SpecTargetUI::TimeRend(const TimeLiner*, ImDrawList*) {
    std::string playerName = "无";
    if (auto* pOBing = this->CS2Entitys->TryGetObservingPawn()) {
        auto* pController = this->CS2Entitys
            ->GetBaseEntityFromHandle(tks::MRead(pOBing->m_hController()))
            ->As<CS2::CCSPlayerController>();
            if (pController) {
            playerName = tks::Memory::ReadString(pController->m_iszPlayerName())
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
    this->pUico = this->FindModule<tks::UICoordinator>();
    this->SendUIRoot(this->GetName(), [](auto uico, auto&&...) {
        try {
            ins->Window(uico);
        }
        catch (const std::exception& e) {
            ins->LogWarning(e.what());
        }
        });

    return true;
}