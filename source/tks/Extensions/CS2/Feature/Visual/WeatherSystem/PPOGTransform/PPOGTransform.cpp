#include "PPOGTransform.hpp"
#include <tks/ThirdParty/cs2_dumper/particles_dll.hpp>
#include <tks/ThirdParty/cs2_dumper/animationsystem_dll.hpp>
#include <tks/ThirdParty/hlae/binutils.h>

static void* bufferVtable[38]{};// -1 + 0~36
static void** pVtable = &bufferVtable[1];
static CS2::PPOG::InitializeNewParticles_t rawInitializeNewParticles = nullptr;

static_assert(cs2_dumper::schemas::particles_dll::C_INIT_PositionPlaceOnGround::m_nIgnoreCP == 0xC60,
    "C_INIT_PositionPlaceOnGround outdated");

bool PPOGTransform::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/particles.dll", [](auto&&...) {
        auto particles_dll = tks::Memory::DllModule(L"particles.dll");
        auto target = particles_dll.GetTextRegion().FindRegion(CS2::Signatures::Particle::Pos_PPOG_Load).Data();

        void** rawVtable = (void**)Afx::BinUtils::FindClassVtable(particles_dll.hModule,
            ".?AVC_INIT_PositionPlaceOnGround@@", 0, 0);
        std::memcpy(&bufferVtable[0], rawVtable - 1, 38 * sizeof(void*));
        rawInitializeNewParticles = (CS2::PPOG::InitializeNewParticles_t)rawVtable[34];
        pVtable[34] = (void*)OnInitializeNewParticles;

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
    lit->z = 1.0f;

    *reinterpret_cast<void***>(pINIT) = pVtable;

    return tks::Hook::Then::Continue;
}

void PPOGTransform::OnInitializeNewParticles(__int64* self, __int64  attrBlock,
    int first, int count, int attributeMask, DWORD* flags) {

    constexpr uint64_t OFF_BASE = 0x2E0;   // a2[46].m128_u64[0]，-1.0f 槽基址
    constexpr uint64_t OFF_STRD = 0x461;   // a2[70].m128_u8[1]，行跨度
    constexpr uint32_t KILLV = 0xBF800000u; // -1.0f

    const char* pa = reinterpret_cast<const char*>(attrBlock);
    const uint64_t kb = *reinterpret_cast<const uint64_t*>(pa + OFF_BASE);
    const int stride = *reinterpret_cast<const unsigned char*>(pa + OFF_STRD);

    auto slot_of = [&](int i) -> uint32_t* {
        const int v7 = first + i;
        const uint64_t idx = static_cast<uint64_t>(v7 / 4) * stride + (v7 & 3);  // 先转 64 位再乘
        return reinterpret_cast<uint32_t*>(kb + 4ull * idx);
    };

    uint32_t* snap = nullptr;
    std::unique_ptr<uint32_t[]> heap;
    if (count <= 4096) {
        snap = static_cast<uint32_t*>(_alloca(static_cast<size_t>(count) * sizeof(uint32_t)));
    }
    else {
        heap.reset(new (std::nothrow) uint32_t[count]); // 不零初始化
        if (!heap) {
            // 我觉得这里不会分配失败
            ins->LogError(std::format("内存分配失败！"));
            return rawInitializeNewParticles(self, attrBlock, first, count, attributeMask, flags);
        }
        snap = heap.get();
    }

    for (int i = 0; i < count; ++i) snap[i] = *slot_of(i);
    rawInitializeNewParticles(self, attrBlock, first, count, attributeMask, flags);
    for (int i = 0; i < count; ++i) {
        uint32_t* s = slot_of(i);
        const uint32_t now = *s;
        *reinterpret_cast<LONG*>(s) = static_cast<LONG>(now == KILLV ? snap[i] : KILLV);
    }
}