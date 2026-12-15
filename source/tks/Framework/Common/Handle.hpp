#pragma once
#include <compare>
#include <cstdint>
#include <atomic>

// MulNX资源句柄
class TKSHandle {
private:
    constexpr inline static uint64_t Invalid = 0xFFFFFFFFFFFFFFFF;
    inline static std::atomic<uint64_t> CurrentHandleValue = 16;
    uint64_t Value;
public:
    // 默认构造函数创建无效句柄
    TKSHandle() {
        this->Value = TKSHandle::Invalid;
    }
    static TKSHandle CreateHandle() {
        TKSHandle handle{};
        handle.Value = TKSHandle::CurrentHandleValue.fetch_add(1);
        return handle;
    }
    bool IsValid()const {
        return this->Value != TKSHandle::Invalid;
    }
    uint64_t GetValue()const {
        return this->Value;
    }
    bool operator == (const TKSHandle& Other)const = default;
    auto operator<=>(const TKSHandle&)const = default;
};
namespace std {
    template<>
    struct hash<TKSHandle> {
        size_t operator()(const TKSHandle& Handle)const noexcept {
            return std::hash<uint64_t>{}(Handle.GetValue());
        }
    };
}