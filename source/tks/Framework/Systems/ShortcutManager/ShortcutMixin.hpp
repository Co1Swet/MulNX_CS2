#pragma once
#include <tks/Framework/Core/Module/IModule.hpp>

namespace tks {
    class ShortcutManager;
    template<typename T>
    class ShortcutMixin {
        T* This() { return static_cast<T*>(this); }
        ShortcutManager* pShortcutManager = nullptr;
    public:
        ShortcutMixin() {
            This()->preInits.push_back([this]() {
                this->pShortcutManager = This()->FindModule<ShortcutManager>();
                return true;
                });
        }
        const ShortcutManager* Shortcut()const {
            return this->pShortcutManager;
        }
    };
}