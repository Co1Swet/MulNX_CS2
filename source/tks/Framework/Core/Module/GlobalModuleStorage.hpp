#pragma once
#include "IModule.hpp"
#include <exception>
#include <memory>
#include <utility>

namespace tks {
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
    class GlobalModuleStorage;

    template<typename T>
    class GlobalModuleStorageImpl final {
        friend GlobalModuleStorage<T>;
        union Storage {
            T object;

            Storage() noexcept {}
            ~Storage() {}
        };
        inline static Storage storage{};
        static void Destroy(IModule* module) noexcept {
            static_cast<T*>(module)->~T();
        }

        template<typename... Args>
        static GlobalModuleOwner StartLifetime(Args&&... args) {
            ::new (static_cast<void*>(&storage.object)) T(std::forward<Args>(args)...);
            return GlobalModuleOwner(
                std::addressof(storage.object),
                GlobalModuleDeleter{ &Destroy });
        }
        static T& ins() noexcept {
            return storage.object;
        }        
    };

    template<typename T>
    class GlobalModuleStorage {
    public:
        class Accessor final {
        public:
            constexpr T* operator->() const noexcept {
                return std::addressof(GlobalModuleStorageImpl<T>::ins());
            }
            constexpr T& operator*() const noexcept {
                return GlobalModuleStorageImpl<T>::ins();
            }
            constexpr operator T&() const noexcept {
                return GlobalModuleStorageImpl<T>::ins();
            }
        };

        template<typename... Args>
        static GlobalModuleOwner StartLifetime(Args&&... args) {
            return GlobalModuleStorageImpl<T>::StartLifetime(std::forward<Args>(args)...);
        }
    };
}