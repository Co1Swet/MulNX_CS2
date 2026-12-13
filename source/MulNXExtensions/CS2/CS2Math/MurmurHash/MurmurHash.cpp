#include "MurmurHash.hpp"

uint64_t CS2::MurmurHash64B(const void* key, int len, uint64_t seed) {
    const uint32_t m = 0x5bd1e995;
    const int r = 24;

    uint32_t h1 = uint32_t(seed) ^ len;
    uint32_t h2 = uint32_t(seed >> 32);

    const uint32_t* data = (const uint32_t*)key;

    while (len >= 8) {
        uint32_t k1 = *data++;
        k1 *= m; k1 ^= k1 >> r; k1 *= m;
        h1 *= m; h1 ^= k1;
        len -= 4;

        uint32_t k2 = *data++;
        k2 *= m; k2 ^= k2 >> r; k2 *= m;
        h2 *= m; h2 ^= k2;
        len -= 4;
    }

    if (len >= 4) {
        uint32_t k1 = *data++;
        k1 *= m; k1 ^= k1 >> r; k1 *= m;
        h1 *= m; h1 ^= k1;
        len -= 4;
    }

    switch (len) {
    case 3: h2 ^= ((unsigned char*)data)[2] << 16;
    case 2: h2 ^= ((unsigned char*)data)[1] << 8;
    case 1: h2 ^= ((unsigned char*)data)[0];
        h2 *= m;
    };

    h1 ^= h2 >> 18; h1 *= m;
    h2 ^= h1 >> 22; h2 *= m;
    h1 ^= h2 >> 17; h1 *= m;
    h2 ^= h1 >> 19; h2 *= m;

    uint64_t h = h1;

    h = (h << 32) | h2;

    return h;
}

uint32_t CS2::Murmurhash2Lower(const char* str, int len, uint32_t seed) {
    constexpr auto m = 0x5bd1e995;
    constexpr auto r = 24;

    auto h = seed ^ len;
    auto i = 0;

    while (len >= 4) {
        auto k = static_cast<uint32_t>((str[i] >= 'A' && str[i] <= 'Z') ? str[i] + 32 : str[i]) |
            (static_cast<uint32_t>((str[i + 1] >= 'A' && str[i + 1] <= 'Z') ? str[i + 1] + 32 : str[i + 1]) << 8) |
            (static_cast<uint32_t>((str[i + 2] >= 'A' && str[i + 2] <= 'Z') ? str[i + 2] + 32 : str[i + 2]) << 16) |
            (static_cast<uint32_t>((str[i + 3] >= 'A' && str[i + 3] <= 'Z') ? str[i + 3] + 32 : str[i + 3]) << 24);

        k *= m;
        k ^= k >> r;
        k *= m;

        h *= m;
        h ^= k;

        i += 4;
        len -= 4;
    }
    switch (len) {
    case 3: h ^= static_cast<uint32_t>((str[i + 2] >= 'A' && str[i + 2] <= 'Z') ? str[i + 2] + 32 : str[i + 2]) << 16; [[fallthrough]];
    case 2: h ^= static_cast<uint32_t>((str[i + 1] >= 'A' && str[i + 1] <= 'Z') ? str[i + 1] + 32 : str[i + 1]) << 8; [[fallthrough]];
    case 1: h ^= static_cast<uint32_t>((str[i] >= 'A' && str[i] <= 'Z') ? str[i] + 32 : str[i]); h *= m;
    }

    h ^= h >> 13;
    h *= m;
    h ^= h >> 15;

    return h;
}