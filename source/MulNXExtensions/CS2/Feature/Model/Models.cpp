#include "Models.hpp"
#include <Intro/Bases.hpp>
#include "ViewModelController/ViewModelController.hpp"
#include "SkinConfigger/SkinConfigger.hpp"
#include "SkinController/SkinController.hpp"
#include "SkinModelFixer/SkinModelFixer.hpp"

using MulNX::Core::CreateModule;

MulNX::Core::ModuleManager& CreateCS2ModelModules(MulNX::Core::ModuleManager& manager) {
    manager
        | CreateModule<ViewModelController>
        | CreateModule<SkinConfigger>
        | CreateModule<SkinController>
        | CreateModule<SkinModelFixer>
        ;
    return manager;
}
