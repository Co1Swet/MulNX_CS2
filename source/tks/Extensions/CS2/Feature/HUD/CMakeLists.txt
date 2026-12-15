add_library(CS2HUD STATIC
    BombSpotController/BombSpotController.cpp
    DeathMsgController/DeathMsgController.cpp
    KeyboardOverlay/KeyboardOverlay.cpp
    HookTeamCounter/HookTeamCounter.cpp

    HookSpotVisible/HookSpotVisible.cpp
    HookSpotStyle/HookSpotStyle.cpp
    HookSpotColor/HookSpotColor.cpp
    
    FlashRenderController/FlashRenderController.cpp
    HookHealthAmmoCenter/HookHealthAmmoCenter.cpp
    HookDamageReport/HookDamageReport.cpp
    RewardFix/RewardFix.cpp
    DeathFix/DeathFix.cpp
    ThrowableTextFix/ThrowableTextFix.cpp
    HUDs.cpp
)

target_link_libraries(CS2HUD PUBLIC
    CS2Support
)