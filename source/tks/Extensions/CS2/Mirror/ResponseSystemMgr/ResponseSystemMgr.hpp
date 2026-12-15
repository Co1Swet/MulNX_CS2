#pragma once
#include <Intro/CSModuleBase.hpp>

namespace CS2 {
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
        using Dtor_t = void (*)(CResponseCriteriaSet*);
        inline static Dtor_t pDtor = nullptr;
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

    struct CResponseQueryResult {
        using Ctor_t = CResponseQueryResult * (*)(CResponseQueryResult*);
        inline static Ctor_t pCtor = nullptr;
        using Dtor_t = void (*)(CResponseQueryResult*);
        inline static Dtor_t pDtor = nullptr;

        uint8_t unk;           // 也许是类型/状态码
        char    str1[192];      // [Out + 1]   内联字符串 1 (容纳 191 字符 + 1个\0)
        char    str2[192];      // [Out + 193] 内联字符串 2 (容纳 191 字符 + 1个\0)
        uint8_t pad[127]; // 我猜测其实没有这么大，但是可以这么大

        CResponseQueryResult() {
            this->pCtor(this);
        }
        ~CResponseQueryResult() {
            this->pDtor(this);
        }
    };

    class ResponseSystem {
    public:
        virtual ~ResponseSystem() = delete;
        virtual bool Query(CS2::CResponseCriteriaSet*, CResponseQueryResult*, void* unk3 = nullptr) = 0;
    };

    class CResponseSystemManager {
    public:
        virtual ~CResponseSystemManager() = delete;
        virtual void unk001() = 0;
        virtual ResponseSystem* GetResponseSystem() = 0;
    };
}

class ResponseSystemMgr final :public CSModule<ResponseSystemMgr> {
    CS2::CResponseSystemManager** ppResponseSystemManager = nullptr;

    bool Init()override;
public:
    CS2::ResponseSystem* GetResponseSystem();
};