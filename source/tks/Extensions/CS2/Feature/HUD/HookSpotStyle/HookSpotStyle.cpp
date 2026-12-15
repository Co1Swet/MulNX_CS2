#include "HookSpotStyle.hpp"

enum TeamSytle :uint64_t {
    CT = 9,
    T = 13,
    Enemy = 17
};

void HookSpotStyle::Menu() {
    tks::UI::Checkbox("隐藏雷达玩家头像数字显示", this->hideNumLabel);
    tks::UI::Checkbox("当观战具体玩家时转换观战外框", this->transSpecLabel);
    tks::UI::Checkbox("修复敌方玩家使用红色图标", this->repairEnenyStyle);
}

bool HookSpotStyle::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](tks::Message& msg) {
        // 修改小地图上地方玩家图标的绘制样式
        auto Pos_Spot_WriteMaybeEnumToChangeRadarPlayerDraw = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Spot::Pos_WriteMaybeEnumToChangeRadarPlayerDraw);
        ins->hkPos_Spot_WriteMaybeEnumToChangeRadarPlayerDraw = tks::Hook::Create(Pos_Spot_WriteMaybeEnumToChangeRadarPlayerDraw.Data(), [](tks::Hook* hk, RegContext* ctx) {
            if (!ins->repairEnenyStyle.load(std::memory_order_acquire))return tks::Hook::Then::Continue;
            uint64_t Enum = ctx->rbx;
            auto pOBing = ins->CS2Entitys->TryGetObservingPawn();
            if (!pOBing)return tks::Hook::Then::Continue;
            try {
                auto OBingTeam = tks::MRead(pOBing->m_iTeamNum());
                if (OBingTeam == CS2::ui8TeamNum::CT && Enum == T) {
                    ctx->rbx = Enemy;
                }
                else if (OBingTeam == CS2::ui8TeamNum::T && Enum == CT) {
                    ctx->rbx = Enemy;
                }
            }
            catch (...) {

            }
            return tks::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_Spot_WriteMaybeEnumToChangeRadarPlayerDraw, "Pos_Spot_WriteMaybeEnumToChangeRadarPlayerDraw");
        // 修改玩家图标的具体绘制组件样式
        auto pFunc_FinallyUpdatePlayerState = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Spot::Func_FinallyUpdatePlayerState).FindFuncStart();
        ins->hkFunc_FinallyUpdatePlayerState = tks::Hook::Create(pFunc_FinallyUpdatePlayerState.Data(), [](tks::Hook* hk, RegContext* ctx) {
            if (ins->hideNumLabel.load(std::memory_order_acquire)) {
                ctx->rdx &= ~1ULL;
            }
            if (ins->transSpecLabel.load(std::memory_order_acquire) && ins->CS2Entitys->TryGetObservingPawn()) {
                if (ctx->rdx & (1ULL << 27)) {          // 如果 bit 27 是 1
                    ctx->rdx &= ~(1ULL << 27);          // 清零 bit 27
                    ctx->rdx |= (1ULL << 28);          // 置位 bit 28
                }
            }
            return tks::Hook::Then::Continue;
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkFunc_FinallyUpdatePlayerState, "Func_FinallyUpdatePlayerState");
        });

    this->UIRegisterCallback("UI.HUDRadar", [](auto&&...) {ins->Menu();});

    return true;
}