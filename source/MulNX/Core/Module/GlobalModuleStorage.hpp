#pragma once
#include "IModule.hpp"
#include <cstddef>
#include <exception>
#include <memory>
#include <new>
#include <utility>

namespace MulNX {
    struct GlobalModuleDeleter {
        using DestroyFunction = void (*)(IModule*) noexcept;
        DestroyFunction destroy = nullptr;

        void operator()(IModule* module) const noexcept {
            if (!module) return;
            if (!this->destroy) std::terminate();
            this->destroy(module);
        }
    };

    using GlobalModuleOwner = std::unique_ptr<IModule, GlobalModuleDeleter>;

    template<typename T>
    class GlobalModuleStorageImpl final {
        union Storage {
            T object;

            Storage() noexcept {}
            ~Storage() {}
        };

        inline static Storage storage{};

        static void Destroy(IModule* module) noexcept {
            static_cast<T*>(module)->~T();
        }

    public:
        template<typename... Args>
        static GlobalModuleOwner StartLifetime(Args&&... args) {

            ::new (static_cast<void*>(&storage.object)) T(std::forward<Args>(args)...);
            return GlobalModuleOwner(
                std::addressof(storage.object),
                GlobalModuleDeleter{ &Destroy });
        }

        static T& Ins() noexcept {
            return storage.object;
        }
    };

    template<typename T>
    class GlobalModuleStorage {
    public:
        template<typename... Args>
        static GlobalModuleOwner StartLifetime(Args&&... args) {
            return GlobalModuleStorageImpl<T>::StartLifetime(std::forward<Args>(args)...);
        }

        static T& Ins() noexcept {
            return GlobalModuleStorageImpl<T>::Ins();
        }
    };
}
