#pragma once
#include <tks/Framework/Core/Module/ModuleBase.hpp>

namespace tks {
    class UICoordinator;
    class UINode {
    public:
        std::string name{};
        using UICB = void(*)(UICoordinator*, tks::Message* msg);
        UICB Render = nullptr;
        MulNXHandle hSelf{};
        MulNXHandle HModule{};
        static tks::UINode Create(tks::IModule* pModule);
    };
}