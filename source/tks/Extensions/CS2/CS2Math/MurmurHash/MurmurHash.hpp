#pragma once

namespace CS2 {
    // 64-bit hash for 32-bit platforms
    // Credit
    // https://www.ncbi.nlm.nih.gov/IEB/ToolBox/CPP_DOC/lxr/source/src/util/checksum/murmurhash/MurmurHash2.cxx#0140
    uint64_t MurmurHash64B(const void* key, int len, uint64_t seed);

    uint32_t Murmurhash2Lower(const char* str, int len, uint32_t seed);
}