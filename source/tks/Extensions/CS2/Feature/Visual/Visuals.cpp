#include "Visuals.hpp"
#include <Intro/Bases.hpp>
#include "ESPBox/ESPBox.hpp"
#include "ESPSkeleton/ESPSkeleton.hpp"
#include "SmokeController/SmokeController.hpp"
#include "TeamIDRenderController/TeamIDRenderController.hpp"
#include "TeamIDColorController/TeamIDColorController.hpp"
#include "TrailsController/TrailsController.hpp"
#include "GlowController/GlowController.hpp"
#include "SkyController/SkyController.hpp"
#include "SpecTargetUI/SpecTargetUI.hpp"
#include "WorldDraw/WorldDraw.hpp"
#include "WeatherSystem/WeatherSystem.hpp"
#include "WeatherSystem/PPOGTransform/PPOGTransform.hpp"

using tks::Framework::CreateModule;

tks::Framework::ModuleManager& CreateCS2VisualModules(tks::Framework::ModuleManager& manager) {
    manager
        | CreateModule<ESPBox>
        | CreateModule<ESPSkeleton>
        | CreateModule<SpecTargetUI>

        // CS2 视觉功能模块
        | CreateModule<GlowController>
        | CreateModule<SkyController>
        | CreateModule<TrailsController>
        | CreateModule<SmokeController>
        | CreateModule<TeamIDColorController>
        | CreateModule<TeamIDRenderController>
        | CreateModule<WeatherSystem>
        | CreateModule<PPOGTransform>
        //| CreateModule<WorldDraw>
        ;

    return manager;
}