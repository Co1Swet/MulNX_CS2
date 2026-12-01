#include "HookSpotStyle.hpp"

enum TeamSytle :uint64_t {
    CT = 9,
    T = 13,
    Enemy = 17
};

void HookSpotStyle::Menu() {
    MulNX::UI::Checkbox("隐藏雷达玩家头像数字显示", this->hideNumLabel);
    MulNX::UI::Checkbox("当观战具体玩家时转换观战外框", this->transSpecLabel);
    MulNX::UI::Checkbox("修复敌方玩家使用红色图标", this->repairEnenyStyle);
}

bool HookSpotStyle::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [this](MulNX::Message& msg) {
        // 修改小地图上地方玩家图标的绘制样式
        auto Pos_Spot_WriteMaybeEnumToChangeRadarPlayerDraw = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Spot::Pos_WriteMaybeEnumToChangeRadarPlayerDraw);
        this->hkPos_Spot_WriteMaybeEnumToChangeRadarPlayerDraw = MulNX::Hook::Create(Pos_Spot_WriteMaybeEnumToChangeRadarPlayerDraw.Data(), [this](MulNX::Hook* hk, RegContext* ctx) {
            if (!this->repairEnenyStyle.load(std::memory_order_acquire))return MulNX::Hook::Then::Continue;
            uint64_t Enum = ctx->rbx;
            auto pOBing = this->CS2Entitys->TryGetObservingPawn();
            if (!pOBing)return MulNX::Hook::Then::Continue;
            try {
                auto OBingTeam = MulNX::MRead(pOBing->m_iTeamNum());
                if (OBingTeam == CS2::ui8TeamNum::CT && Enum == T) {
                    ctx->rbx = Enemy;
                }
                else if (OBingTeam == CS2::ui8TeamNum::T && Enum == CT) {
                    ctx->rbx = Enemy;
                }
            }
            catch (...) {

            }
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        this->RegisterAttachHook(this->hkPos_Spot_WriteMaybeEnumToChangeRadarPlayerDraw, "Pos_Spot_WriteMaybeEnumToChangeRadarPlayerDraw");
        // 修改玩家图标的具体绘制组件样式
        auto pFunc_FinallyUpdatePlayerState = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Spot::Func_FinallyUpdatePlayerState).FindFuncStart();
        this->hkFunc_FinallyUpdatePlayerState = MulNX::Hook::Create(pFunc_FinallyUpdatePlayerState.Data(), [this](MulNX::Hook* hk, RegContext* ctx) {
            if (this->hideNumLabel.load(std::memory_order_acquire)) {
                ctx->rdx &= ~1ULL;
            }
            if (this->transSpecLabel.load(std::memory_order_acquire) && this->CS2Entitys->TryGetObservingPawn()) {
                if (ctx->rdx & (1ULL << 27)) {          // 如果 bit 27 是 1
                    ctx->rdx &= ~(1ULL << 27);          // 清零 bit 27
                    ctx->rdx |= (1ULL << 28);          // 置位 bit 28
                }
            }
            return MulNX::Hook::Then::Continue;
            }) | value_or_throw;
        this->RegisterAttachHook(this->hkFunc_FinallyUpdatePlayerState, "Func_FinallyUpdatePlayerState");
        });

    this->UIRegisterCallback("UI.HUDRadar", [this](auto&&...) {this->Menu();});

    return true;
}