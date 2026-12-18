add_library(CS2Visual STATIC
    ESPBox/ESPBox.cpp
    GlowController/GlowController.cpp
    SmokeController/SmokeController.cpp
    TeamIDColorController/TeamIDColorController.cpp
    TeamIDRenderController/TeamIDRenderController.cpp
    TrailsController/TrailsController.cpp
    SkyController/SkyController.cpp
    ESPSkeleton/ESPSkeleton.cpp
    SpecTargetUI/SpecTargetUI.cpp
    WorldDraw/WorldDraw.cpp
    WeatherSystem/WeatherSystem.cpp
    Visuals.cpp
    WeatherSystem/PPOGTransform/PPOGTransform.cpp
)

target_link_libraries(CS2Visual PUBLIC
    CS2Support
)