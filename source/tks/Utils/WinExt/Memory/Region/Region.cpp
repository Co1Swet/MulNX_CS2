#include "Region.hpp"
#include <tks/Core/Config/Config.hpp>

MulNX::Memory::Region::Region(uintptr_t Base, size_t Size) :
    Base(Base), Size(Size),
    RawSize(Size) {
    this->Protection = 0;
    if (!this->IsValid()) return;
    MEMORY_BASIC_INFORMATION mbi;
    if (VirtualQuery(reinterpret_cast<LPCVOID>(Base), &mbi, sizeof(mbi)) == 0) {
        this->Base = 0;
        this->Size = 0;
        return;
    }
    this->Protection = mbi.Protect;
}

std::optional<uint8_t*> MulNX::Memory::Region::FindHead(const uint8_t* Begin, const uint8_t Byte)const {
    for (const uint8_t* Current = Begin; Current < this->End(); ++Current) {
        if (*Current == Byte) {
            return const_cast<uint8_t*>(Current);
        }
    }
    return std::nullopt;
}

bool MulNX::Memory::Region::MatchPattern(const uint8_t* Address, const Pattern& Pattern)const {
    for (size_t i = 0; i < Pattern.size(); ++i) {
        if (Pattern[i].has_value() && Address[i] != Pattern[i].value()) {
            return false;//当前字节不匹配
        }
    }
    return true;//完全匹配
}

bool MulNX::Memory::Region::TryResize(size_t NewSize) {
    if (this->Size < NewSize) {
        // 不能扩大
        return false;
    }
    this->Size = NewSize;
    return true;
}

MulNX::Memory::Region MulNX::Memory::Region::FindRegion(const Pattern& pattern, std::source_location loc) const {
    for (const uint8_t* Current = this->Begin(); Current < this->End();) {
        auto FoundHead = this->FindHead(Current, *pattern.First());
        if (!FoundHead.has_value()) {
            break;//未找到更多匹配
        }
        if (pattern.size() > static_cast<size_t>(this->End() - FoundHead.value())) {
            break;
        }
        if (this->MatchPattern(FoundHead.value(), pattern)) {
            //找到匹配，返回对应内存区域
            return MulNX::Memory::Region(reinterpret_cast<uintptr_t>(FoundHead.value()), pattern.size());
        }
        //继续寻找下一个匹配头
        Current = FoundHead.value() + 1;
    }
#ifdef MULNX_STRICT
    MulNX::ErrorTerminate("找不到地址", loc);
#endif
    return Region::InValid();//未找到匹配
}

MulNX::Memory::Region MulNX::Memory::Region::FindFuncStart() {
    // 只有有效区域才能搜索函数头
    if (!this->IsValid())
        return Region::InValid();

    const uint8_t* const regionEnd = this->End();         // 原来的结束地址
    const uint8_t* const regionStart = this->Begin();    // 原来的起始地址
    const uint8_t* scanPtr = regionStart - 1;            // 从基址前一个字节开始

    // 设定最大向上搜索范围，防止跑到不可读内存或跨模块
    constexpr ptrdiff_t kMaxSearchSize = 0x1000;         // 4096 字节
    const uint8_t* const searchLimit = regionStart - kMaxSearchSize;

    while (scanPtr >= searchLimit) {
        if (*scanPtr == 0xCC) {                          // 找到 int3 填充
            const uint8_t* funcEntry = scanPtr + 1;      // 函数入口 = int3 后第一个字节
            uintptr_t newBase = reinterpret_cast<uintptr_t>(funcEntry);
            size_t newSize = regionEnd - funcEntry;      // 保持原结束位置不变
            return Region(newBase, newSize);
        }
        --scanPtr;
    }
    // 在限定范围内未找到 int3，返回无效区域
    return Region::InValid();
}

uint8_t* MulNX::Memory::Region::TryGetCallTarget() {
    if (!this->IsValid()) return nullptr;
    if (this->Size < 5) return nullptr;
    const uint8_t* p = this->Begin();
    if (p[0] != 0xE8) return nullptr;
    int32_t rel = 0;
    std::memcpy(&rel, p + 1, sizeof(rel));
    return reinterpret_cast<uint8_t*>(
        static_cast<int64_t>(this->Base) + 5 + rel);
}
uint8_t* MulNX::Memory::Region::TryGetLeaTarget()const {
    if (!this->IsValid()) return nullptr;
    if (this->Size < 6) return nullptr;
    const uint8_t* p = this->Begin();
    size_t i = 0;
    if ((p[i] & 0xF0) == 0x40) ++i;
    if (i + 2 > this->Size || p[i] != 0x8D) return nullptr;
    const uint8_t modrm = p[i + 1];
    if ((modrm & 0xC7) != 0x05) return nullptr;
    const size_t dispOff = i + 2;
    if (dispOff + 4 > this->Size) return nullptr;
    int32_t rel = 0;
    std::memcpy(&rel, p + dispOff, sizeof(rel));
    const uint8_t* next = p + dispOff + 4;
    return const_cast<uint8_t*>(next + rel);
}
uint8_t* MulNX::Memory::Region::TryGetMovRipTarget()const {
    if (!this->IsValid()) return nullptr;

    const uint8_t* p = this->Begin();
    const size_t    n = this->Size;
    size_t          i = 0;

    // 跳过所有前缀：段前缀(cs:等) / 操作数大小 / 地址大小 / LOCK / REP / REX
    while (i < n) {
        const uint8_t b = p[i];
        const bool isLegacyPrefix =
            b == 0x2E || b == 0x36 || b == 0x3E || b == 0x26 ||   // 段前缀（含 cs:）
            b == 0x64 || b == 0x65 ||                             // FS/GS
            b == 0x66 || b == 0x67 ||                             // operand/address size
            b == 0xF0 || b == 0xF2 || b == 0xF3;                  // LOCK / REP
        const bool isRex = (b & 0xF0) == 0x40;                    // REX.W/R/X/B
        if (isLegacyPrefix || isRex) { ++i; continue; }
        break;
    }

    // opcode(1) + ModRM(1) + disp32(4) = 6 字节
    if (i + 6 > n)               return nullptr;
    if (p[i] != 0x8B)            return nullptr;   // MOV r64, r/m64

    const uint8_t modrm = p[i + 1];
    if ((modrm & 0xC7) != 0x05)  return nullptr;   // mod=00 且 r/m=101 (RIP相对)

    int32_t rel = 0;
    std::memcpy(&rel, p + i + 2, sizeof(rel));

    const uint8_t* next = p + i + 2 + 4;           // 下一条指令地址
    return const_cast<uint8_t*>(next + rel);       // RIP + disp32
}