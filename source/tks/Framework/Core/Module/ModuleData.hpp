#pragma once
#include "IModule.hpp"
#include <tks/Framework/Systems/I18nManager/I18n.hpp>
#include <tks/Framework/Common/Exception.hpp>

namespace tks {
    namespace Framework {
        class Core;
    }
    class UINode;
    class ModuleData :public IModule {
    public:
        tks::Framework::Core* Core = nullptr;
        std::vector<std::move_only_function<bool()>> bootstraps{};
        std::vector<std::move_only_function<bool()>> preInits{};
        std::vector<std::move_only_function<bool()>> postInits{};
        std::vector<std::move_only_function<bool()>> preDeinits{};
        std::vector<std::move_only_function<bool()>> postDeinits{};
    };
}