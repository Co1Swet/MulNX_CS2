#include "AntiVoiceBan.hpp"

bool AntiVoiceBan::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](auto) {
        auto target = ins->CS2->client.GetTextRegion()
            .FindRegion(CS2::Signatures::Sound::Func_ProcessVoiceBan).FindFuncStart().Data();

        ins->hkProcessVoiceBan = MulNX::Hook::Create(target, [](MulNX::Hook* hk, RegContext* ctx) {
            ctx->r8 = 0;
            return MulNX::Hook::Then::Continue;
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkProcessVoiceBan, "ProcessVoiceBan");
        });

    return true;
}