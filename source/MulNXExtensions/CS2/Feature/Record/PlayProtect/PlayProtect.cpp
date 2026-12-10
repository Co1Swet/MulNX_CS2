#include "PlayProtect.hpp"

void PlayProtect::Menu() {
    ImGui::Text("Demo播放保护");
    MulNX::UI::Checkbox("防止Demo播放结束", this->preventEndOfMatch);
    MulNX::UI::Checkbox("强制Demo播放结束时暂停", this->forceDemoPauseAtEnd);
}

bool PlayProtect::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](auto&&...) {
        auto t = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Demo::CCSGO_EndOfMatch_Activate).Data();
        ins->hkCCSGO_EndOfMatch_Activate = MulNX::Hook::Create(t, [](MulNX::Hook* hk, RegContext* ctx) -> MulNX::Hook::Then {
            if (ins->preventEndOfMatch.load(std::memory_order_acquire)) {
                return MulNX::Hook::Then::Return;
            }
            return MulNX::Hook::Then::Continue;
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkCCSGO_EndOfMatch_Activate, "hkCCSGO_EndOfMatch_Activate");
        });

    this->SubscribeSync("Hook/LoadLibraryExW/engine2.dll", [](auto&&...) {
        auto t = ins->CS2->engine2.GetTextRegion().FindRegion(CS2::Signatures::Demo::Pos_CDemoPlayer_InternalReadPacket_CheckFlag_DemoPauseAtEnd).Data();
        ins->hkPos_CDemoPlayer_InternalReadPacket_CheckFlag_DemoPauseAtEnd = MulNX::Hook::Create(t, [](MulNX::Hook* hk, RegContext* ctx) -> MulNX::Hook::Then {
            if (ins->forceDemoPauseAtEnd.load(std::memory_order_acquire)) {
                return MulNX::Hook::Then::SkipAllAndContinue;
            }
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_CDemoPlayer_InternalReadPacket_CheckFlag_DemoPauseAtEnd, "hkPos_CDemoPlayer_InternalReadPacket_CheckFlag_DemoPauseAtEnd");
        });

    this->UIRegisterCallback("UI.MulNXControl", [](auto&&...) {
        ins->Menu();
        });

    return true;
}