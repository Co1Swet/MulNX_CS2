#include "TeamIDRenderController.hpp"
#include <MulNX/Base/UI/UI.hpp>

void TeamIDRenderController::Menu() {
    MulNX::UI::Checkbox("Team ID隐藏敌方", this->hideEnemyTeamID);
}

bool TeamIDRenderController::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [this](MulNX::Message& msg) {
        auto target = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Hud::PosTeamID_CmpForHide);
        auto jmp = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Hud::PosTeamID_xxIt);
        this->hkPosTeamID_CmpForHide = MulNX::Hook::Create(target.Data(), [this](MulNX::Hook* hk, RegContext* ctx) {
            return this->HandleForShowTeamID((CS2::C_CSPlayerPawn*)ctx->rbx);
            }, true, { .userJmpTarget = (uintptr_t)jmp.Begin() }) | value_or_throw;
        this->RegisterAttachHook(this->hkPosTeamID_CmpForHide,
            "cl_teamid_overhead_maxdist_spec is read here for the comparison to decide Team ID display where rbx is C_CSPlayerPawn*");
        });

    (*this)
        .SubscribeAsync<void>("TeamID/HideEnemy/Enable")
        .SubscribeAsync<void>("TeamID/HideEnemy/Disable")
        ;

    this->UIRegisterCallback("UI.3DVision", [this](auto&&...) {return this->Menu();});
    this->SendTask("Update", "CSControl", [this]() {
        this->Update();
        return true;
        });

    return true;
}
void TeamIDRenderController::ProcessMsg(MulNX::Message& msg) {
    switch (msg.type) {
    case "TeamID/HideEnemy/Enable"_hash:
        this->hideEnemyTeamID = true;
        break;
    case "TeamID/HideEnemy/Disable"_hash:
        this->hideEnemyTeamID = false;
        break;
    }
}
MulNX::Hook::Then TeamIDRenderController::HandleForShowTeamID(CS2::C_CSPlayerPawn* pCSPlayerPawn) {
    if (!this->hideEnemyTeamID.load(std::memory_order_acquire))return MulNX::Hook::Then::Continue;
    try {
        auto pOBPawn = this->CS2Entitys->TryGetObservingPawn();
        if (!pOBPawn)return MulNX::Hook::Then::Continue;
        auto OBTeam = MulNX::MRead(pOBPawn->m_iTeamNum());

        auto team = MulNX::MRead(pCSPlayerPawn->m_iTeamNum());
        if (team == OBTeam) {
            return MulNX::Hook::Then::Continue; // 继续按照旧有距离规则进行判断
        }
        // 跳转到使得迭代器更新的循环尾，继续下一个对象
        // xmm寄存器已经被新版本钩子保存了，这里应当认为安全
        return MulNX::Hook::Then::JmpUserSettedTarget;
    }
    catch (const std::exception& e) {
        this->LogError(std::format("在控制Team ID显示时遇到错误：{}", e.what()));
    }
    return MulNX::Hook::Then::Continue;
}