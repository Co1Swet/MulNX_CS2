#pragma once
#include <Mirror/SceneSystem/SceneSystem.hpp>

class RendCtrlCenter final :public CSModule<RendCtrlCenter> {
    SceneSystem* pSceneSystem = nullptr;
    class RendCtrlAPI* pRendCtrlAPI = nullptr;
    class CloudController* pCloudController = nullptr;
    class CSReShadeController* pCSReShadeController = nullptr;

    std::unique_ptr<tks::Hook> hkRenderService_OnClientOutput = nullptr;
    void OnClientOutput();

    std::unique_ptr<tks::Hook> hkDrawSceneData = nullptr;
    tks::Hook::Then OnDrawSceneData(tks::Hook* hk, RegContext* ctx);

    SceneSystem::DrawCurrentPrimitives_t pDrawCurrentPrimitives = nullptr;
    SceneSystem::DrawSceneData_t pDrawSceneData = nullptr;

    inline static thread_local CS2::SoftwareCommandList* pLastListBeforePanorama = nullptr;
    std::unique_ptr<tks::Hook> hkInitDrawingData = nullptr;
    SceneSystem::InitDrawingData_t pRawInitDrawingData = nullptr;
    tks::Hook::Then OnInitDrawingData(tks::Hook* hk, RegContext* ctx);

    std::unique_ptr<tks::Hook> hkCommit = nullptr;
    tks::Hook::Then OnCommit(tks::Hook* hk, RegContext* ctx);

    std::unique_ptr<tks::Hook> hkPos_Ret_SceneSystem_CreateRenderContextPtr1_With_Fmt_LayerClear = nullptr;
    tks::Hook::Then OnCreateRenderContextPtr1_With_Fmt_LayerClear(tks::Hook* hk, RegContext* ctx);
    std::unique_ptr<tks::Hook> hkPos_Ret_SceneSystem_CreateRenderContextPtr2_With_UpdateBuffers = nullptr;
    tks::Hook::Then OnCreateRenderContextPtr2_With_UpdateBuffers(tks::Hook* hk, RegContext* ctx);

    bool Init()override;
};