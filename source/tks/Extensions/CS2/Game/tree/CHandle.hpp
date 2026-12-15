#pragma once
#include <cstdint>

namespace CS2 {
    class CBaseHandle {
    public:
        uint32_t value;
        CBaseHandle(uint32_t handle) :value(handle) {}
        int GetIndexInEntityList() { return this->value & 0x7FFF; }
        bool Valid() { return this->value != 0xFFFFFFFF; }

        bool operator<(const CBaseHandle& rhs) const noexcept {
            return this->value < rhs.value;
        }

        bool operator==(const CBaseHandle& rhs) const noexcept {
            return this->value == rhs.value;
        }

        CBaseHandle() :value(0xFFFFFFFF) {}
    };

    template<typename T>
    class CHandle :public CBaseHandle {
    public:

    };

    struct CResourceBinding {
        void* pData;
    };

    template <typename T>
    struct CStrongHandle {
        const CResourceBinding* binding;
    };
}