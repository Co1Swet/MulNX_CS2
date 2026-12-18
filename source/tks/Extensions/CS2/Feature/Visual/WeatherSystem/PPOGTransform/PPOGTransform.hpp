#pragma once
#include <Intro/Intros.hpp>

namespace CS2::PPOG {
    using InitializeNewParticles_t = void(*)(__int64* self,
        __int64  attrBlock, int first, int count, int attributeMask, DWORD* flags);
}

class PPOGTransform final :public CSModule<PPOGTransform> {
    std::unique_ptr<tks::Hook> hkPos_PPOG_Load = nullptr;
    tks::Hook::Then OnPos_PPOG_Load(tks::Hook* hk, RegContext* ctx);

    static void OnInitializeNewParticles(__int64* self,
        __int64  attrBlock, int first, int count, int attributeMask, DWORD* flags);

    bool Init()override;
};