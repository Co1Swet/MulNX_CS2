#include "SceneSystem.hpp"

bool SceneSystem::Init() {

    this->SubscribeSync("Hook/LoadLibraryExW/scenesystem.dll", [](MulNX::Message& msg) {
        ins->pDrawCurrentPrimitives = (DrawCurrentPrimitives_t)ins->CS2->scenesystem.GetTextRegion()
            .FindRegion(CS2::Signatures::SceneSystem::Func_DrawCurrentPrimitives).Data();

        ins->pDrawSceneData = (DrawSceneData_t)ins->CS2->scenesystem.GetTextRegion()
            .FindRegion(CS2::Signatures::SceneSystem::Func_DrawSceneData).Data();

        ins->pInitDrawingData = (InitDrawingData_t)ins->CS2->scenesystem.GetTextRegion()
            .FindRegion(CS2::Signatures::SceneSystem::Func_InitDrawingData).Data();
        });

    return true;
}