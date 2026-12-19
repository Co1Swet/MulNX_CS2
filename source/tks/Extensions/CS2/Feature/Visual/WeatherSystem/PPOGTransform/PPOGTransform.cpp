#include "PPOGTransform.hpp"
#include <tks/ThirdParty/cs2_dumper/particles_dll.hpp>
#include <tks/ThirdParty/cs2_dumper/animationsystem_dll.hpp>
#include <tks/ThirdParty/hlae/binutils.h>

static void* bufferVtable[38]{};// -1 + 0~36
static void** pVtable = &bufferVtable[1];
static CS2::PPOG::InitializeNewParticles_t rawInitializeNewParticles = nullptr;

bool PPOGTransform::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/particles.dll", [](auto&&...) {
        auto particles_dll = tks::Memory::DllModule(L"particles.dll");
        auto target = particles_dll.GetTextRegion().FindRegion(CS2::Signatures::Particle::Pos_PPOG_Load).Data();

        void** rawVtable = (void**)Afx::BinUtils::FindClassVtable(particles_dll.hModule,
            ".?AVC_INIT_PositionPlaceOnGround@@", 0, 0);
        std::memcpy(&bufferVtable[0], rawVtable - 1, 38 * sizeof(void*));
        rawInitializeNewParticles = (CS2::PPOG::InitializeNewParticles_t)rawVtable[34];
        pVtable[34] = (void*)&ins->OnInitializeNewParticles;

        ins->hkPos_PPOG_Load = tks::Hook::Create(target, [](tks::Hook* hk, RegContext* ctx) {
            return ins->OnPos_PPOG_Load(hk, ctx);
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_PPOG_Load, "hkPos_PPOG_Load");
        });
    return true;
}
tks::Hook::Then PPOGTransform::OnPos_PPOG_Load(tks::Hook* hk, RegContext* ctx) {
    char* pINIT = reinterpret_cast<char*>(ctx->rsi);

    auto* lit = reinterpret_cast<DirectX::XMFLOAT3*>(pINIT +
        cs2_dumper::schemas::particles_dll::C_INIT_PositionPlaceOnGround::m_vecTraceDir +
        cs2_dumper::schemas::animationsystem_dll::CParticleVecInput::m_vLiteralValue);
    if (std::abs(lit->z - 11.4514f) > 0.001f) return tks::Hook::Then::Continue;

    *reinterpret_cast<void***>(pINIT) = pVtable;

    return tks::Hook::Then::Continue;
}

void PPOGTransform::OnInitializeNewParticles(CS2::ParticleInitPlaceOnGround* pINIT_PositionPlaceOnGround,
    CS2::ParticleCollection* pCollection, int first, int count, int attributeMask, int* pFlags) {

    using Vec3 = DirectX::XMFLOAT3;

    if (!pCollection) return; // 别的不查了，v社要是传nullptr认了

    const auto nIgnoreCP = pINIT_PositionPlaceOnGround->m_nIgnoreCP;
    const auto pRuntimeCtx = pINIT_PositionPlaceOnGround->m_pRuntimeCtx;
    const auto bSetNormal = pINIT_PositionPlaceOnGround->m_bSetNormal;

    uint32_t osm;
    switch (pINIT_PositionPlaceOnGround->m_nTraceSet) {
    case CS2::ParticleTraceSet_t::PARTICLE_TRACE_SET_STATIC: osm = 0b0001;break;
    case CS2::ParticleTraceSet_t::PARTICLE_TRACE_SET_STATIC_AND_KEYFRAMED: osm = 0b0011;break;
    case CS2::ParticleTraceSet_t::PARTICLE_TRACE_SET_DYNAMIC: osm = 0b0110;break;
    default: osm = 0b1111;break;
    }

    const auto attr = pCollection->Attr(pINIT_PositionPlaceOnGround->m_nAttribute.m_Value);
    const auto queryCtx = pCollection->iface->MakeQuery(pCollection, nIgnoreCP);

    for (int idx = first; idx < first + count; ++idx) {
        Vec3 start = attr.Vec3At(idx);
        Vec3 end{ start.x, start.y, start.z + 3800.0f }; // 我觉得没有哪一张地图会导致3800都不够用 

        CS2::CGameTrace tr; // 实际上做了一些特别的初始化

        pCollection->iface->Trace(&end, &start, queryCtx, pRuntimeCtx, *pFlags, osm, &tr, bSetNormal);
        if (tr.fraction != 1.0f) {
            pCollection->Attr(1).MarkKill(idx);
            continue;
        }
        pCollection->iface->Trace(&start, &end, queryCtx, pRuntimeCtx, *pFlags, osm, &tr, bSetNormal);
        if (tr.fraction != 1.0f) {
            pCollection->Attr(1).MarkKill(idx);
            continue;
        }
    }
}