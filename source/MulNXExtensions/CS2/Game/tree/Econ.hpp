#pragma once
#include <Game/CSUtils/KeyValues.hpp>

namespace CS2 {
    class CCSWeaponBaseVData {
    public:
        int32_t* m_nKillAward() { return Schema<int32_t>(this, cs2_dumper::schemas::client_dll::CCSWeaponBaseVData::m_nKillAward); }
    };

    class CEconItemDefinition {
    public:
        virtual ~CEconItemDefinition() = delete;
        virtual void unk001() = 0;
        virtual const char* GetUIToken() = 0;
        virtual void unk003() = 0;
        virtual void unk004() = 0;
        virtual void unk005() = 0;
        virtual void unk006() = 0;
        virtual void unk007() = 0;
        virtual void unk008() = 0;
        virtual CS2::KeyValues* GetKV() = 0;
    };

    class CEconItemAttribute {
    public:
        uint16_t* m_iAttributeDefinitionIndex() { return Schema<uint16_t>(this, cs2_dumper::schemas::client_dll::CEconItemAttribute::m_iAttributeDefinitionIndex); }
        float* m_flValue() { return Schema<float>(this, cs2_dumper::schemas::client_dll::CEconItemAttribute::m_flValue); }
        float* m_flInitialValue() { return Schema<float>(this, cs2_dumper::schemas::client_dll::CEconItemAttribute::m_flInitialValue); }
        int32_t* m_nRefundableCurrency() { return Schema<int32_t>(this, cs2_dumper::schemas::client_dll::CEconItemAttribute::m_nRefundableCurrency); }
        bool* m_bSetBonus() { return Schema<bool>(this, cs2_dumper::schemas::client_dll::CEconItemAttribute::m_bSetBonus); }
    };

    class CAttributeManager {
    public:
        CHandle<C_BaseEntity>* m_hOuter() { return Schema<CHandle<C_BaseEntity>>(this, cs2_dumper::schemas::client_dll::CAttributeManager::m_hOuter); }
    };

    class CAttributeList {
    public:
        C_UtlVectorEmbeddedNetworkVar<CEconItemAttribute>* m_Attributes() { return Schema<C_UtlVectorEmbeddedNetworkVar<CEconItemAttribute>>(this, cs2_dumper::schemas::client_dll::CAttributeList::m_Attributes); }
        CAttributeManager** m_pManager() { return Schema<CAttributeManager*>(this, cs2_dumper::schemas::client_dll::CAttributeList::m_pManager); }
    };

    class C_EconItemView {
    public:
        uint16_t* m_iItemDefinitionIndex() { return Schema<uint16_t>(this, cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemDefinitionIndex); }
        uint32_t* m_iItemIDHigh() { return Schema<uint32_t>(this, cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemIDHigh); }
        uint32_t* m_iAccountID() { return Schema<uint32_t>(this, cs2_dumper::schemas::client_dll::C_EconItemView::m_iAccountID); }
        bool* m_bInitialized() { return Schema<bool>(this, cs2_dumper::schemas::client_dll::C_EconItemView::m_bInitialized); }
        using name161 = char[161];
        name161* m_szCustomName() { return Schema<name161>(this, cs2_dumper::schemas::client_dll::C_EconItemView::m_szCustomName); }
        name161* m_szCustomNameOverride() { return Schema<name161>(this, cs2_dumper::schemas::client_dll::C_EconItemView::m_szCustomNameOverride); }
        CAttributeList* m_AttributeList() { return Schema<CAttributeList>(this, cs2_dumper::schemas::client_dll::C_EconItemView::m_AttributeList); }

        using GetFromItemID_t = CS2::C_EconItemView* (*) (uint64_t);
        inline static GetFromItemID_t pGetFromItemID = nullptr;
        using GetVData_t = CCSWeaponBaseVData * (*)(C_EconItemView*);
        inline static GetVData_t pGetVData = nullptr;

        virtual ~C_EconItemView() = delete;
        virtual void unk001() = 0;
        virtual void unk002() = 0;
        virtual void unk003() = 0;
        virtual void unk004() = 0;
        virtual void unk005() = 0;
        virtual void unk006() = 0;
        virtual void unk007() = 0;
        virtual void unk008() = 0;
        virtual void unk009() = 0;
        virtual void unk010() = 0;
        virtual void unk011() = 0;
        virtual void unk012() = 0;
        virtual void unk013() = 0;
        virtual void unk014() = 0;
        virtual void unk015() = 0;
        virtual CEconItemDefinition* GetEconItemDefinition() = 0;
    };

    class C_AttributeContainer :public CAttributeManager {
    public:
        C_EconItemView* m_Item() { return Schema<C_EconItemView>(this, cs2_dumper::schemas::client_dll::C_AttributeContainer::m_Item); }
    };

    // 这下面的个人认为没必要细看，当然也不要去写入之类的，用游戏的构造析构即可

    // 80B/项：BD70 的 80LL*v9 与 dtor 的 80LL*v3 互证
    struct CriteriaEntry {
        uint8_t  meta[10];
        char     value[64]; // V_strncpy(v12, a3, 64)
        uint16_t unk74;
        float    weight; // +76..+79：*(float*)(...+76) = a4  → 5.0f
    };

    struct CriteriaBitmap {
        uint32_t covered;       // +0x20 / set+32：BD70 写 v15
        uint32_t dwordCount;    // +0x24 / set+36：n2
        union                   // +0x28 / set+40：<=2 DWORD 内联，否则堆指针
        {
            uint32_t inlineBits[2];
            uint32_t* pBits;
        } bits;
    };

    struct CResponseCriteriaSet {
        void* vftable;             // +0x00  CResponseCriteriaSet::`vftable'
        uint16_t size;                // +0x08  dtor 循环计数 *(WORD*)(set+8)
        uint16_t allocAndFlags;       // +0x0A  &0x7FFF = 容量；bit15 = 标志
        uint32_t growSize;            // +0x0C  sub_180CEA0F0(set+8, 0, 1) 推断 = 1
        CriteriaEntry* elements;      // +0x10  80B * (allocAndFlags & 0x7FFF)

        uint16_t firstFreeSentinel;   // +0x18  = 0xFFFF（+24 低 WORD）
        uint16_t maxSlotPlusOne;      // +0x1A  = 0（+26 高 WORD，BD70 读作 int16 v15）
        int16_t  freeListHead;        // +0x1C  = -1（+28，dtor 的 free-list head）
        uint16_t pad30;               // +0x1E

        CriteriaBitmap bitmap;        // +0x20..+0x2F

        uint8_t  allowOverwrite;      // +0x30  ctor = 1；BD70 的 else-if 判据
        std::byte pad[0x8];

        using Ctor_t = CResponseCriteriaSet * (*)(CResponseCriteriaSet*);
        inline static Ctor_t pCtor = nullptr;
        using Dtor_t = CResponseCriteriaSet * (*)(CResponseCriteriaSet*);
        inline static Ctor_t pDtor = nullptr;
        using SetStr_t = void(*)(CResponseCriteriaSet*, const char*, const char*, float, int);
        inline static SetStr_t pSetStr = nullptr;

        CResponseCriteriaSet() {
            this->pCtor(this);
        }
        ~CResponseCriteriaSet() {
            this->pDtor(this);
        }

        void SetStr(const char* key, const char* value, float weight, int flag = 0) {
            return this->pSetStr(this, key, value, weight, flag);
        }
    };
}