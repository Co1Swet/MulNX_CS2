#include "Models.hpp"
#include <Intro/Bases.hpp>
#include "ViewModelController/ViewModelController.hpp"
#include "SkinConfigger/SkinConfigger.hpp"
#include "SkinController/SkinController.hpp"
#include "SkinModelFixer/SkinModelFixer.hpp"

using tks::Framework::CreateModule;

tks::Framework::ModuleManager& CreateCS2ModelModules(tks::Framework::ModuleManager& manager) {
    manager
        | CreateModule<ViewModelController>
        | CreateModule<SkinConfigger>
        | CreateModule<SkinController>
        | CreateModule<SkinModelFixer>
        ;
    return manager;
}
