#pragma once
#include <Intro/Intros.hpp>
#include <Mirror/Physics/Physics.hpp>

// 选这个是这个肯定有合法的上下文，v社应该不至于在这里弄出答辩
// vpcf应该还是要好好写，比如ParticleTraceSet_t，但是也许可以强制指定掩码忽略vpcf的？

namespace CS2::PPOG {
    using InitializeNewParticles_t = void(*)(__int64* self,
        __int64  attrBlock, int first, int count, int attributeMask, DWORD* flags);
}

namespace CS2 {
    struct ParticleCollection;
    struct ParticleQueryIface {
        virtual ~ParticleQueryIface() = delete;
        virtual void vf_08() = 0;
        virtual void vf_10() = 0;
        virtual void vf_18() = 0;
        virtual void Trace(const DirectX::XMFLOAT3* start, const DirectX::XMFLOAT3* end,
            uintptr_t, uintptr_t, int, uint32_t mask, CS2::CGameTrace* out, unsigned flags) = 0;
        virtual void vf_28() = 0;
        virtual void vf_30() = 0;
        virtual void vf_38() = 0;
        virtual void vf_40() = 0;
        virtual void vf_48() = 0;
        virtual void vf_50() = 0;
        virtual void vf_58() = 0;
        virtual void vf_60() = 0;
        virtual void vf_68() = 0;
        virtual void vf_70() = 0;
        virtual void vf_78() = 0;
        virtual void vf_80() = 0;
        virtual void vf_88() = 0;
        virtual void vf_90() = 0;
        virtual void vf_98() = 0;
        virtual uintptr_t MakeQuery(ParticleCollection* col, unsigned) = 0;
    };

    struct ParticleCollection {
        uint8_t  pad_0000[0x1D8];
        ParticleQueryIface* iface;          // +0x1D8
        uint8_t  pad_01E0[0x2D8 - 0x1E0];   // = 0xF8
        int64_t  attrBase[49];
        uint8_t  attrStride[49];

        // 一个 SoA 属性视图：基址 + 每 block 的 4 字节单元数（stride）
        struct ParticleAttribute {
            uint8_t* base = nullptr;   // attrBase[id]
            uint8_t  stride = 0;         // attrStride[id]

            // idx 的 lane/block 布局：lane = idx & 3, block = idx >> 2
            // x 字节偏移 = 4 * (lane + block * stride)，y = x + 16，z = x + 32
            // 这三个 +16/+32 是 4 个 float 槽的固定间距（一个 block 装 4 lane）
            float* ElementPtr(int idx) const {
                const uint32_t lane = static_cast<uint32_t>(idx) & 3u;
                const uint32_t block = static_cast<uint32_t>(idx) >> 2;
                return reinterpret_cast<float*>(base + 4ull * (lane + block * stride));
            }
            DirectX::XMFLOAT3 Vec3At(int idx) const {
                auto* p = ElementPtr(idx);          // x
                return { p[0], p[4], p[8] };        // y = +16B, z = +32B
            }
            void MarkKill(int idx) const {
                *ElementPtr(idx) = -1.0;
            }
        };
        ParticleAttribute Attr(int id) const {
            return { reinterpret_cast<uint8_t*>(attrBase[id]), attrStride[id] };
        }
    };

    // Alignment: 4
    // Member count: 4
    enum class ParticleTraceSet_t : uint32_t {
        PARTICLE_TRACE_SET_ALL = 0x0,
        PARTICLE_TRACE_SET_STATIC = 0x1,
        PARTICLE_TRACE_SET_STATIC_AND_KEYFRAMED = 0x2,
        PARTICLE_TRACE_SET_DYNAMIC = 0x3
    };

    struct ParticleAttributeIndex_t {
        int32_t m_Value = 0x0; // int32
    };

    struct ParticleInitPlaceOnGround {
        // 0x0000 .. 0xC2F: m_flOffset (0x1E8) / m_flMaxTraceLength (0x360) /
        //                  m_vecTraceDir (0x4D8) / m_CollisionGroupName (0xBB0) 总之一堆乱七八糟用不上的东西
        uint8_t  pad_0000[0xC30];
        // trace 碰撞过滤枚举，映射成 4-bit mask: 1->0b0001, 2->0b0011, 3->0b0110, 其他->0b1111
        ParticleTraceSet_t m_nTraceSet;
        uint8_t  pad_0C34[4];
        // 运行时 trace 上下文（schema 未定义，逆向读出，传给 Trace 的 Ctx）
        uintptr_t m_pRuntimeCtx;
        int32_t  m_nTraceMissBehavior;
        bool     m_bIncludeWater;
        uint8_t  pad_0C45[3];
        ParticleAttributeIndex_t  m_nAttribute;
        bool     m_bSetPXYZOnly;
        bool     m_bSetNormal;
        uint8_t  pad_0C4E[2];
        int32_t  m_nGroundNormalAttribute;
        bool     m_bOffsetonColOnly;
        uint8_t  pad_0C55[3];
        float    m_flOffsetByRadiusFactor;
        int32_t  m_nPreserveOffsetCP;
        int32_t  m_nIgnoreCP;
    };

    static_assert(offsetof(ParticleInitPlaceOnGround, m_nTraceSet) == 0xC30, "");
    static_assert(offsetof(ParticleInitPlaceOnGround, m_pRuntimeCtx) == 0xC38, "");
    static_assert(offsetof(ParticleInitPlaceOnGround, m_nTraceMissBehavior) == 0xC40, "");
    static_assert(offsetof(ParticleInitPlaceOnGround, m_bIncludeWater) == 0xC44, "");
    static_assert(offsetof(ParticleInitPlaceOnGround, m_nAttribute) == 0xC48, "");
    static_assert(offsetof(ParticleInitPlaceOnGround, m_bSetPXYZOnly) == 0xC4C, "");
    static_assert(offsetof(ParticleInitPlaceOnGround, m_bSetNormal) == 0xC4D, "");
    static_assert(offsetof(ParticleInitPlaceOnGround, m_nGroundNormalAttribute) == 0xC50, "");
    static_assert(offsetof(ParticleInitPlaceOnGround, m_bOffsetonColOnly) == 0xC54, "");
    static_assert(offsetof(ParticleInitPlaceOnGround, m_flOffsetByRadiusFactor) == 0xC58, "");
    static_assert(offsetof(ParticleInitPlaceOnGround, m_nPreserveOffsetCP) == 0xC5C, "");
    static_assert(offsetof(ParticleInitPlaceOnGround, m_nIgnoreCP) == 0xC60, "");
}

class PPOGTransform final :public CSModule<PPOGTransform> {
    std::unique_ptr<tks::Hook> hkPos_PPOG_Load = nullptr;
    tks::Hook::Then OnPos_PPOG_Load(tks::Hook* hk, RegContext* ctx);

    static void OnInitializeNewParticles(CS2::ParticleInitPlaceOnGround* pINIT_PositionPlaceOnGround,
        CS2::ParticleCollection* pCollection, int first, int count, int attributeMask, int* pFlags);

    bool Init()override;
};