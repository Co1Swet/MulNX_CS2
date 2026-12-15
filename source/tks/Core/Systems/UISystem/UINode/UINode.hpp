#pragma once
#include <tks/Core/Core/Module/ModuleBase.hpp>

namespace MulNX {
    class UICoordinator;
    class UINode {
    public:
        std::string name{};
        using UICB = void(*)(UICoordinator*, MulNX::Message* msg);
        UICB Render = nullptr;
        MulNXHandle hSelf{};
        MulNXHandle HModule{};
        static MulNX::UINode Create(MulNX::IModule* pModule);
    };
}