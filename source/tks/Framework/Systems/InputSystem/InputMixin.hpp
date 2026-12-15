#pragma once
#include <tks/Framework/Core/Module/IModule.hpp>

namespace tks {
    class InputSystem;
    template<typename T>
    class InputMixin {
        T* This() { return static_cast<T*>(this); }
    public:
        InputSystem* pInputSystem = nullptr;
        
        InputMixin() {
            This()->preInits.push_back([this]() {
                this->pInputSystem = This()->FindModule<InputSystem>();
                return true;
                });
        }
    };
}