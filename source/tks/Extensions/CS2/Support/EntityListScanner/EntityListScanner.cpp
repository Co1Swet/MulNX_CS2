#include "EntityListScanner.hpp"
#include <tks/Core/Base/UI/UI.hpp>


void EntityListScanner::Window() {
    auto w = MulNX::UI::RAIIWindow("实体列表探测器", this->showWindow);
    if (!w || !w.ShouldDraw())return;

    for (int i = 0;i < 64;++i) {
        auto* entity = this->CS2Entitys->GetBaseEntity(i);
        if (!entity)continue;

        auto* controller = entity->As<CS2::CCSPlayerController>();

        auto hPawn = MulNX::MRead(controller->m_hPlayerPawn());

        auto* pawn = this->CS2Entitys->GetBaseEntityFromHandle(hPawn.GetIndexInEntityList())->As<CS2::C_CSPlayerPawn>();
        if (!pawn)continue;

        auto id = MulNX::MRead(controller->m_steamID());
        auto userName = MulNX::Memory::ReadString(controller->m_iszPlayerName()).value_or({});

        auto info = std::format("检测到实体列表第{}项，是玩家{}，steam ID为{}", i, userName, id);
        ImGui::TextUnformatted(info.c_str());
    }
}

bool EntityListScanner::Init() {
    this->SendUIRoot(this->GetName(), [](auto&&...) {
        try {
            return ins->Window();
        }
        catch (MulNX::Exception& e) {
            ins->LogError(e);
        };
        });

    this->UIRegisterCallback("UI.Advanced", [](auto&&...) {
        MulNX::UI::Checkbox("实体列表信息", ins->showWindow);
        });

    return true;
}