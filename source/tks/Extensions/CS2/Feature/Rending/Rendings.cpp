#include "Rendings.hpp"
#include <Intro/Bases.hpp>
#include "CSReShadeController/CSReShadeController.hpp"
#include "RendCtrlAPI/RendCtrlAPI.hpp"
#include "RendCtrlCenter/RendCtrlCenter.hpp"
#include "CloudController/CloudController.hpp"

using tks::Framework::CreateModule;

tks::Framework::ModuleManager& CreateCS2RendingModules(tks::Framework::ModuleManager& manager) {
    manager
        | CreateModule<CSReShadeController>
        | CreateModule<RendCtrlAPI>
        | CreateModule<RendCtrlCenter>
        | CreateModule<CloudController>
        ;
    return manager;
}
