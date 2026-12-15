#include "SoundCircleFix.hpp"

bool SoundCircleFix::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](MulNX::Message& msg) {
        auto Pos_CallGetPawnUpdateCirclePos = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Sound::Pos_CallGetPawnUpdateCirclePos).Data();
        ins->hkPos_CallGetPawnUpdateCirclePos = MulNX::Hook::Create(Pos_CallGetPawnUpdateCirclePos, [](MulNX::Hook* hk, RegContext* ctx) {
            if (!ins->enable.load())return MulNX::Hook::Then::Continue;
            auto pOBing = ins->CS2Entitys->TryGetObservingPawn();
            if (pOBing)ctx->rax = (uint64_t)pOBing;
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_CallGetPawnUpdateCirclePos, "Pos_CallGetPawnUpdateCirclePos");

        auto Pos_CallGetPawnMaybeLocalPawnsAsyncSoundEnque = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Sound::Pos_CallGetPawnMaybeLocalPawnsAsyncSoundEnque).Data();
        Pos_CallGetPawnMaybeLocalPawnsAsyncSoundEnque -= 5;
        ins->hkPos_CallGetPawnMaybeLocalPawnsAsyncSoundEnque = MulNX::Hook::Create(Pos_CallGetPawnMaybeLocalPawnsAsyncSoundEnque, [](MulNX::Hook* hk, RegContext* ctx) {
            if (!ins->enable.load())return MulNX::Hook::Then::SkipAllAndContinue;
            auto pOBing = ins->CS2Entitys->TryGetObservingPawn();
            if (pOBing)ctx->rax = (uint64_t)pOBing;
            return MulNX::Hook::Then::SkipAllAndContinue;
            }, true, { .callRawFirst = true }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_CallGetPawnMaybeLocalPawnsAsyncSoundEnque, "Pos_CallGetPawnMaybeLocalPawnsAsyncSoundEnque");

        auto Pos_CallGetPawnMaybeOtherAsyncSoundEnque = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Sound::Pos_CallGetPawnMaybeOtherAsyncSoundEnque).Data();
        ins->hkPos_CallGetPawnMaybeOtherAsyncSoundEnque = MulNX::Hook::Create(Pos_CallGetPawnMaybeOtherAsyncSoundEnque, [](MulNX::Hook* hk, RegContext* ctx) {
            if (!ins->enable.load())return MulNX::Hook::Then::Continue;
            try {
                auto pOBing = ins->CS2Entitys->TryGetObservingPawn();
                if (!pOBing)return MulNX::Hook::Then::Continue;
                ctx->rax = std::bit_cast<uint64_t>(pOBing);
            }
            catch (std::exception& e) {
                ins->LogError(e.what());
            }
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_CallGetPawnMaybeOtherAsyncSoundEnque, "Pos_CallGetPawnMaybeOtherAsyncSoundEnque");
        });

    return true;
}