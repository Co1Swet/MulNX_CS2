#include "AddrTool.hpp"
#include <Windows.h>
#include <Zydis/Zydis.h>

MulNX::Addr::TargetInfo MulNX::Addr::AnalyseTarget(uint8_t* target) {
    ZydisDecoder decoder;
    ZydisDecoderInit(&decoder, ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64);

    MulNX::Addr::TargetInfo targetInfo{};

    uint8_t* currentBegin = target;
    std::ptrdiff_t currentCmdSize = 1;
    for (;;++currentCmdSize) {
        MulNX::Memory::Asm::Code currentCmd(currentBegin, currentBegin + currentCmdSize);

        ZydisDecodedInstruction instr;
        ZydisDecodedOperand operands[ZYDIS_MAX_OPERAND_COUNT];
        ZyanStatus status = ZydisDecoderDecodeFull(&decoder,
            currentCmd.data(),
            currentCmd.size(),
            &instr, operands);

        if (!ZYAN_SUCCESS(status)) {
            continue;
        }
        else {
            MulNX::Addr::AsmCmdInfo info;
            info.addr = currentBegin;
            info.size = currentCmdSize;
            info.code = currentCmd;
            targetInfo.Cmds.push_back(std::move(info));

            currentBegin += currentCmdSize;
            currentCmdSize = 0;
        }
        if (reinterpret_cast<uintptr_t>(currentBegin) - reinterpret_cast<uintptr_t>(target) > 20) {
            break;
        }
    }
    return targetInfo;
}

void* MulNX::Addr::TryAlloc(uintptr_t target, size_t size) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);

    // 将 DWORD 转换为 uintptr_t 以避免位扩展警告
    uintptr_t allocGran = static_cast<uintptr_t>(si.dwAllocationGranularity); // 通常 64KB
    uintptr_t pageSize = static_cast<uintptr_t>(si.dwPageSize);              // 通常 4KB

    // 将 size 向上对齐到页面大小
    size = (size + pageSize - 1) & ~(pageSize - 1);

    // 搜索范围：target ± 1GB
    const uintptr_t range = 1024ULL * 1024 * 1024;  // 1GB
    uintptr_t startAddr = (target > range) ? (target - range) : 0x10000; // 避免低 64KB
    uintptr_t endAddr = target + range;

    const uintptr_t maxUser = 0x7FFFFFFF0000ULL; // 64 位用户空间上限示例

    if (endAddr > maxUser) endAddr = maxUser;

    // 步长取分配粒度与 1MB 中较大者
    uintptr_t step = std::max(allocGran, static_cast<uintptr_t>(1024 * 1024));

    // 1. 尝试直接在 target 处分配
    LPVOID p = VirtualAlloc(reinterpret_cast<LPVOID>(target), size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (p) return p;

    // 2. 从 target 向低地址和高地址交替尝试
    uintptr_t low = target;
    uintptr_t high = target;

    while (low > startAddr || high < endAddr) {
        // 尝试低地址
        if (low > startAddr) {
            low = (low > step) ? low - step : startAddr;
            // 对齐到分配粒度：注意使用 uintptr_t 类型的掩码
            low = (low + allocGran - 1) & ~(allocGran - 1);
            p = VirtualAlloc(reinterpret_cast<LPVOID>(low), size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
            if (p) return p;
        }

        // 尝试高地址
        if (high < endAddr) {
            high = (high < endAddr - step) ? high + step : endAddr;
            high = high & ~(allocGran - 1);  // 向下对齐
            p = VirtualAlloc(reinterpret_cast<LPVOID>(high), size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
            if (p) return p;
        }
    }

    return nullptr;
}

#include <unordered_map>
#include <cstring>

std::expected<MulNX::Memory::Asm::Code, std::string> MulNX::Addr::FixRelativeInstructions(
    const MulNX::Memory::Asm::Code& raw_code,
    uintptr_t old_base,
    uintptr_t new_base) {
    ZydisDecoder decoder;
    ZydisDecoderInit(&decoder, ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64);

    struct Entry {
        size_t old_off = 0;
        size_t old_len = 0;
        size_t new_len = 0;
        size_t imm_off = 0;      // relative imm 在指令内的字节偏移
        size_t imm_sz = 0;      // imm 字节数 (rel8 => 1, rel32 => 4)
        bool   expand = false;  // 是否 rel8 -> rel32
        bool   valid = false;
        ZydisDecodedInstruction instr{};
        ZydisDecodedOperand ops[ZYDIS_MAX_OPERAND_COUNT]{};
    };

    // ===================== Pass 1: 解码 + 计算每条指令的新长度 =====================
    std::vector<Entry> es;
    size_t off = 0;
    while (off < raw_code.size()) {
        Entry e{};
        e.old_off = off;
        e.valid = ZYAN_SUCCESS(ZydisDecoderDecodeFull(
            &decoder, raw_code.data() + off, raw_code.size() - off,
            &e.instr, e.ops));
        if (!e.valid) {
            e.old_len = e.new_len = raw_code.size() - off;
            es.push_back(e);
            break;
        }
        e.old_len = e.new_len = e.instr.length;

        // 找 relative imm
        for (size_t i = 0; i < e.instr.operand_count; ++i) {
            const auto& op = e.ops[i];
            if (op.type == ZYDIS_OPERAND_TYPE_IMMEDIATE && op.imm.is_relative) {
                e.imm_off = e.instr.raw.imm[i].offset;
                e.imm_sz = e.instr.raw.imm[i].size / 8;
                break;
            }
        }

        // 短跳转：无条件展开
        if (e.instr.meta.branch_type == ZYDIS_BRANCH_TYPE_SHORT &&
            (e.instr.attributes & ZYDIS_ATTRIB_IS_RELATIVE) &&
            e.imm_off > 0) {
            const size_t prefix = e.imm_off - 1;           // opcode 之前的前缀字节数
            const uint8_t opc = raw_code[off + e.imm_off - 1];
            if (opc == 0xEB) {
                e.expand = true;
                e.new_len = prefix + 5;                    // E9 cd
            }
            else if (opc >= 0x70 && opc <= 0x7F) {
                e.expand = true;
                e.new_len = prefix + 6;                    // 0F 8x cd
            }
            else if (opc >= 0xE0 && opc <= 0xE3) {
                return std::unexpected(
                    "loop/loope/loopne/jrcxz 没有 rel32 编码，无法展开为长跳转");
            }
        }

        es.push_back(e);
        off += e.old_len;
    }

    // old_off -> new_off 映射
    std::unordered_map<size_t, size_t> map_off;
    {
        size_t cur = 0;
        for (auto& e : es) { map_off[e.old_off] = cur; cur += e.new_len; }
    }

    // 内部目标 -> 新地址；外部目标 -> 用旧基址推算
    auto resolve_target_new = [&](int64_t tgt_old) -> uintptr_t {
        auto it = map_off.find(static_cast<size_t>(tgt_old));
        return (it != map_off.end()) ? (new_base + it->second)
            : (old_base + static_cast<uintptr_t>(tgt_old));
        };

    // ===================== Pass 2: 生成字节 =====================
    MulNX::Memory::Asm::Code fixed;
    fixed.reserve(raw_code.size() + 32);

    for (auto& e : es) {
        if (!e.valid) {
            fixed.insert(fixed.end(),
                raw_code.begin() + e.old_off,
                raw_code.begin() + e.old_off + e.old_len);
            continue;
        }

        const size_t    new_off = map_off[e.old_off];
        const uintptr_t new_addr = new_base + new_off;
        const int64_t   new_end = static_cast<int64_t>(new_addr + e.new_len);

        std::vector<uint8_t> bytes(raw_code.begin() + e.old_off,
            raw_code.begin() + e.old_off + e.old_len);
        bool handled = false;

        // ---------- 1. 短跳转无条件展开 ----------
        if (e.expand) {
            int8_t orig = 0;
            memcpy(&orig, raw_code.data() + e.old_off + e.imm_off, e.imm_sz);
            const int64_t tgt_old = static_cast<int64_t>(e.old_off + e.old_len) + orig;
            const uintptr_t tgt_new = resolve_target_new(tgt_old);

            const int64_t new_disp = static_cast<int64_t>(tgt_new) - new_end;
            if (new_disp < INT32_MIN || new_disp > INT32_MAX)
                return std::unexpected("短跳转展开后偏移超出 32 位范围");

            const int32_t d32 = static_cast<int32_t>(new_disp);
            const uint8_t opc = raw_code[e.old_off + e.imm_off - 1];

            std::vector<uint8_t> nb;
            nb.reserve(e.new_len);
            // 保留前缀
            nb.insert(nb.end(), bytes.begin(), bytes.begin() + (e.imm_off - 1));
            if (opc == 0xEB) {
                nb.push_back(0xE9);
            }
            else {
                nb.push_back(0x0F);
                nb.push_back(static_cast<uint8_t>(0x80 + (opc - 0x70)));
            }
            const uint8_t* p = reinterpret_cast<const uint8_t*>(&d32);
            nb.insert(nb.end(), p, p + 4);

            bytes = std::move(nb);
            handled = true;
        }

        // ---------- 2. 近跳转 rel32 ----------
        if (!handled &&
            e.imm_sz == 4 &&
            e.instr.meta.branch_type == ZYDIS_BRANCH_TYPE_NEAR &&
            (e.instr.attributes & ZYDIS_ATTRIB_IS_RELATIVE)) {
            int32_t orig = 0;
            memcpy(&orig, raw_code.data() + e.old_off + e.imm_off, 4);
            const int64_t tgt_old = static_cast<int64_t>(e.old_off + e.old_len) + orig;
            const uintptr_t tgt_new = resolve_target_new(tgt_old);

            const int64_t new_disp = static_cast<int64_t>(tgt_new) - new_end;
            if (new_disp < INT32_MIN || new_disp > INT32_MAX)
                return std::unexpected("相对跳转偏移超出 32 位范围，无法修复");

            const int32_t d32 = static_cast<int32_t>(new_disp);
            memcpy(bytes.data() + e.imm_off, &d32, 4);
            handled = true;
        }

        // ---------- 3. RIP 相对寻址 ----------
        if (!handled) {
            for (size_t i = 0; i < e.instr.operand_count; ++i) {
                const auto& op = e.ops[i];
                if (op.type != ZYDIS_OPERAND_TYPE_MEMORY ||
                    op.mem.base != ZYDIS_REGISTER_RIP) continue;

                int64_t orig_disp = 0;
                if (e.instr.raw.disp.size != 0) {
                    const size_t d_off = e.instr.raw.disp.offset;
                    const size_t d_sz = e.instr.raw.disp.size / 8;
                    int32_t raw32 = 0;
                    memcpy(&raw32, raw_code.data() + e.old_off + d_off, d_sz);
                    orig_disp = raw32;
                }

                const int64_t tgt_old = static_cast<int64_t>(e.old_off + e.old_len) + orig_disp;
                const uintptr_t tgt_new = resolve_target_new(tgt_old);

                const int64_t new_disp = static_cast<int64_t>(tgt_new) - new_end;
                if (new_disp < INT32_MIN || new_disp > INT32_MAX)
                    return std::unexpected("RIP 相对偏移超出 32 位范围，无法修复");

                if (e.instr.raw.disp.size != 0) {
                    const size_t d_off = e.instr.raw.disp.offset;
                    const size_t d_sz = e.instr.raw.disp.size / 8;
                    const int32_t d32 = static_cast<int32_t>(new_disp);
                    memcpy(bytes.data() + d_off, &d32, d_sz);
                }
                break;
            }
        }

        fixed.insert(fixed.end(), bytes.begin(), bytes.end());
    }

    return fixed;
}