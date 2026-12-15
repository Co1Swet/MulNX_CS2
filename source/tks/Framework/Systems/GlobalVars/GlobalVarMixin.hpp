#pragma once
#include <tks/Framework/Core/Module/IModule.hpp>

namespace tks {
    class GlobalVars;
    template<typename T>
    class GlobalVarMixin {
        T* This() { return static_cast<T*>(this); }
    protected:
        GlobalVars* pGlobalVars = nullptr;
    public:
        GlobalVarMixin() {
            This()->preInits.push_back([this]() {
                this->pGlobalVars = This()->FindModule<GlobalVars>();
                return true;
                });
        }
    };
}