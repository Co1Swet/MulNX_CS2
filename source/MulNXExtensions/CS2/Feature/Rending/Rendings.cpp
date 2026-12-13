#include "Rendings.hpp"
#include <Intro/Bases.hpp>
#include "CSReShadeController/CSReShadeController.hpp"
#include "RendCtrlAPI/RendCtrlAPI.hpp"
#include "RendCtrlCenter/RendCtrlCenter.hpp"
#include "CloudController/CloudController.hpp"

using MulNX::Core::CreateModule;

MulNX::Core::ModuleManager& CreateCS2RendingModules(MulNX::Core::ModuleManager& manager) {
    manager
        | CreateModule<CSReShadeController>
        | CreateModule<RendCtrlAPI>
        | CreateModule<RendCtrlCenter>
        | CreateModule<CloudController>
        ;
    return manager;
}
