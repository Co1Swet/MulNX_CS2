#include "HUDs.hpp"
#include <Intro/Bases.hpp>
#include "BombSpotController/BombSpotController.hpp"
#include "DeathMsgController/DeathMsgController.hpp"
#include "KeyboardOverlay/KeyboardOverlay.hpp"
#include "HookSpotColor/HookSpotColor.hpp"
#include "HookSpotVisible/HookSpotVisible.hpp"
#include "HookSpotStyle/HookSpotStyle.hpp"
#include "HookTeamCounter/HookTeamCounter.hpp"
#include "FlashRenderController/FlashRenderController.hpp"
#include "HookHealthAmmoCenter/HookHealthAmmoCenter.hpp"
#include "HookDamageReport/HookDamageReport.hpp"
#include "RewardFix/RewardFix.hpp"
#include "DeathFix/DeathFix.hpp"
#include "ThrowableTextFix/ThrowableTextFix.hpp"

using MulNX::Core::CreateModule;

MulNX::Core::ModuleManager& CreateCS2HUDModules(MulNX::Core::ModuleManager& manager) {
    manager
        | CreateModule<DeathMsgController>
        | CreateModule<HookSpotVisible>
        | CreateModule<HookSpotStyle>
        | CreateModule<HookSpotColor>
        | CreateModule<BombSpotController>
        | CreateModule<HookTeamCounter>
        | CreateModule<HookDamageReport>
        | CreateModule<FlashRenderController>
        | CreateModule<HookHealthAmmoCenter>
        | CreateModule<RewardFix>
        | CreateModule<DeathFix>
        | CreateModule<ThrowableTextFix>
        | CreateModule<KeyboardOverlay>
        ;
    return manager;
}