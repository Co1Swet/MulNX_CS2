#include "Views.hpp"
#include <Mirror/CS2Hash/CS2Hash.hpp>
#include <Support/Supports.hpp>
#include "AdvancedViewController/AdvancedViewController.hpp"
#include "CameraSystem/CamSysExt.hpp"
#include "FreeCameraController/FreeCameraController.hpp"
#include "ObserverController/ObserverController.hpp"
#include "ProjectileTracker/ProjectileTracker.hpp"
#include "ViewSmoother/ViewSmoother.hpp"
#include "AutoAim/AutoAim.hpp"
#include "AutoDepth/AutoDepth.hpp"

using MulNX::Core::CreateModule;

MulNX::Core::ModuleManager& CreateCS2ViewModules(MulNX::Core::ModuleManager& manager) {
    manager
        // CS2 低优先级视角控制模块
        | CreateModule<FreeCameraController>
        // CS2 摄像机系统
        | CreateModule<CameraSystem>
        | CreateModule<CamDrawer>
        | CreateModule<CamPackManager>
        | CreateModule<CampathManager>
        | CreateModule<CamMacroManager>
        | CreateModule<CamPlayScheduler>
        // CS2 视角控制功能模块
        | CreateModule<AdvancedViewController>
        | CreateModule<ObserverController>
        | CreateModule<ProjectileTracker>
        | CreateModule<AutoAim>
        | CreateModule<AutoDepth>
        | CreateModule<ViewSmoother>
        ;
    return manager;
}