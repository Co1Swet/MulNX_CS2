#include "Intros.hpp"
#include <Intro/Bases.hpp>
#include "HookWindow/HookWindow.hpp"
#include "HookD3D11/HookD3D11.hpp"
#include "CSController/CSController.hpp"
#include "HookConsole/HookConsole.hpp"
#include "HookEntitySystem/HookEntitySystem.hpp"
#include "HookView/HookView.hpp"
#include "HookGameEvents/HookGameEvents.hpp"
#include "BackgroundEntityScan/BackgroundEntityScan.hpp"
#include "HookGSI/HookGSI.hpp"
#include "GFuncBind/GFuncBind.hpp"
#include "ClientEntitySystem/ClientEntitySystem.hpp"
#include "HookMainLoop/HookMainLoop.hpp"
#include "HookDemo/HookDemo.hpp"

using tks::Framework::CreateModule;

tks::Framework::ModuleManager& CreateCS2IntroModules(tks::Framework::ModuleManager& manager) {
    manager
        | CreateModule<HookWindow>
        | CreateModule<HookD3D11>
        | CreateModule<CSController>
        | CreateModule<GFuncBind>
        | CreateModule<HookDemo>
        | CreateModule<ClientEntitySystem>
        | CreateModule<BackgroundEntityScan>
        | CreateModule<HookConsole>
        | CreateModule<HookView>
        | CreateModule<HookEntitySystem>
        | CreateModule<HookGameEvents>
        | CreateModule<HookGSI>
        | CreateModule<HookMainLoop>
        ;
    return manager;
}
