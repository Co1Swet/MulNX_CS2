#pragma once  

namespace CS2 {
    template<typename T>
    class CUtlVector {
    public:
        int size = 0;
        std::byte pad[0x04];
        T* elements = nullptr;
        unsigned int max_capacity = 0; // +0x10
        int flags = 0; // +0x14  0=几何增长；高两位=外部buffer

        using reference = std::conditional_t<std::is_void_v<T>, void, T>;
        using const_reference = std::conditional_t<std::is_void_v<T>, void, const T>;

        reference operator[](int i) { return this->elements[i]; }
        const_reference operator[](int i) const { return this->elements[i]; }
    };
}