#pragma once
#include <cstdint>

class GFuncBind;

namespace CS2 {
    class CKeyValues_Data {
        friend GFuncBind;
        CKeyValues_Data() = delete;
    public:
        using Internal_GetString_t = const char* (*)(CKeyValues_Data*, const char*, char*, uint64_t);
    private:
        inline static Internal_GetString_t pInternal_GetString = nullptr;
    public:
        const char* Internal_GetString(const char* unk1 = 0, char* unk2 = 0, uint64_t unk3 = 0) {
            return this->pInternal_GetString(this, unk1, unk2, unk3);
        }
    };

    class KeyValues final {
        friend GFuncBind;
        KeyValues() = delete;
    public:
        using SetString_t = void(*)(void*, const char*, const char*);
        using FindKey_t = CKeyValues_Data * (*)(void*, const char*);
        using FindKey2_t = CKeyValues_Data*(*)(void*, const char*, bool);
    private:
        inline static SetString_t pFuncSetString = nullptr;
        inline static FindKey_t pFuncFindKey = nullptr;
        inline static FindKey2_t pFuncFindKey2 = nullptr;
    public:
        void SetString(const char* target, const char* value) {
            this->pFuncSetString(this, target, value);
        }
        CKeyValues_Data* FindKey(const char* name) {
            return this->pFuncFindKey(this, name);
        }
        CKeyValues_Data* FindKey2(const char* name, bool unk) {
            return this->pFuncFindKey2(this, name, unk);
        }
    };
}