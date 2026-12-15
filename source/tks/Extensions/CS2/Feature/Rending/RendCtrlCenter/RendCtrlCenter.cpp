#include "RendCtrlCenter.hpp"
#include <Support/TimeController/TimeController.hpp>
#include <Feature/Rending/RendCtrlAPI/RendCtrlAPI.hpp>
#include <Feature/Rending/CloudController/CloudController.hpp>
#include <Feature/Rending/CSReShadeController/CSReShadeController.hpp>

bool RendCtrlCenter::Init() {
    this->pSceneSystem = this->FindModule<SceneSystem>();
    this->pRendCtrlAPI = this->FindModule<RendCtrlAPI>();
    this->pCloudController = this->FindModule<CloudController>();
    this->pCSReShadeController = this->FindModule<CSReShadeController>();

    this->SubscribeSync("Hook/LoadLibraryExW/rendersystemdx11.dll", [](MulNX::Message& msg) {
        auto rendersystemdx11 = MulNX::Memory::DllModule(L"rendersystemdx11.dll");
        auto pCommit = (uint8_t*)rendersystemdx11.GetTextRegion()
            .FindRegion(CS2::Signatures::Render::Func_SoftwareCommandList_Commit).Data();
        ins->hkCommit = MulNX::Hook::Create(pCommit, [](MulNX::Hook* hk, RegContext* ctx) {
            return ins->OnCommit(hk, ctx);
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkCommit, "SoftwareCommandList::Commit");
        });

    this->SubscribeSync("Hook/LoadLibraryExW/scenesystem.dll", [](MulNX::Message& msg) {
        ins->pDrawSceneData = ins->pSceneSystem->pDrawSceneData;
        ins->pDrawCurrentPrimitives = ins->pSceneSystem->pDrawCurrentPrimitives;

        ins->hkDrawSceneData = MulNX::Hook::Create((uint8_t*)ins->pDrawSceneData, [](MulNX::Hook* hk, RegContext* ctx) {
            return ins->OnDrawSceneData(hk, ctx);
            }, false, { .useXmm = false }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkDrawSceneData, "DrawSceneData");

        ins->hkInitDrawingData = MulNX::Hook::Create((uint8_t*)ins->pSceneSystem->pInitDrawingData, [](MulNX::Hook* hk, RegContext* ctx) {
            return ins->OnInitDrawingData(hk, ctx);
            }, false, { .useXmm = false }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkInitDrawingData, "InitDrawingData");
        ins->pRawInitDrawingData = (SceneSystem::InitDrawingData_t)ins->hkInitDrawingData->pMaybeRawFunc;

        auto t1 = ins->CS2->scenesystem.GetTextRegion().FindRegion(
            CS2::Signatures::Render::Pos_Ret_SceneSystem_CreateRenderContextPtr1_With_Fmt_LayerClear)
            .Data();
        ins->hkPos_Ret_SceneSystem_CreateRenderContextPtr1_With_Fmt_LayerClear = MulNX::Hook::Create(t1, [](MulNX::Hook* hk, RegContext* ctx) {
            return ins->OnCreateRenderContextPtr1_With_Fmt_LayerClear(hk, ctx);
            }, true, { .useXmm = false }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_Ret_SceneSystem_CreateRenderContextPtr1_With_Fmt_LayerClear,
            "hkPos_Ret_SceneSystem_CreateRenderContextPtr1_With_Fmt_LayerClear");

        auto t2 = ins->CS2->scenesystem.GetTextRegion().FindRegion(
            CS2::Signatures::Render::Pos_Ret_SceneSystem_CreateRenderContextPtr2_With_UpdateBuffers)
            .Data();
        ins->hkPos_Ret_SceneSystem_CreateRenderContextPtr2_With_UpdateBuffers = MulNX::Hook::Create(t2, [](MulNX::Hook* hk, RegContext* ctx) {
            return ins->OnCreateRenderContextPtr2_With_UpdateBuffers(hk, ctx);
            }, true, { .useXmm = false }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_Ret_SceneSystem_CreateRenderContextPtr2_With_UpdateBuffers,
            "hkPos_Ret_SceneSystem_CreateRenderContextPtr2_With_UpdateBuffers");
        });

    this->SubscribeSync("Hook/LoadLibraryExW/engine2.dll", [](MulNX::Message& msg) {
        auto t = ins->CS2->engine2.GetTextRegion().FindRegion(CS2::Signatures::Render::RenderService_OnClientOutput);
        ins->hkRenderService_OnClientOutput = MulNX::Hook::Create(t.Data(), [](MulNX::Hook* hk, RegContext* ctx) {
            ins->OnClientOutput();
            return MulNX::Hook::Then::Continue;
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkRenderService_OnClientOutput, "Pos_Call_CInputService_ProcessCommands");
        });

    return true;
}

MulNX::Hook::Then RendCtrlCenter::OnInitDrawingData(MulNX::Hook* hk, RegContext* ctx) {
    if (!this->pCSReShadeController->IsConnnect())return MulNX::Hook::Then::Continue;

    auto& pDrawingData = *(CS2::DrawingData**)&ctx->rcx;
    auto& pSceneView = *(CS2::CSceneView**)&ctx->rdx;
    auto& pSceneLayer = *(CS2::CSceneLayer**)&ctx->r8;
    auto& unkFlags4 = *(uint32_t*)&ctx->r9;
    auto& pszNameSuffix = *hk->GetStackParam<const char*>(ctx, 4);

    this->pRawInitDrawingData(pDrawingData, pSceneView, pSceneLayer, unkFlags4, pszNameSuffix);

    const char* viewPass = pSceneLayer->ViewPass;
    const char* viewName = pSceneView->GetName();

    if (0 == strcmp("Player 0", viewName)) {
        if (0 == strcmp("PostProcessing", viewPass)) {
            this->pLastListBeforePanorama = pDrawingData->pSoftwareCommandList;
        }
        else if (0 == strcmp("Legacy Sniper Scope", viewPass)) {
            pDrawingData->pSoftwareCommandList->QueueCallback(&this->pCSReShadeController->AT2RT_setIdle);
            this->pLastListBeforePanorama = pDrawingData->pSoftwareCommandList;
        }
    }

    return MulNX::Hook::Then::Return;
}

void RendCtrlCenter::OnClientOutput() {
    
}

MulNX::Hook::Then RendCtrlCenter::OnDrawSceneData(MulNX::Hook* hk, RegContext* ctx) {
    auto* pDrawingData = (CS2::DrawingData*)ctx->rcx;
    auto* pSceneData = (CS2::CBaseSceneData*)ctx->rdx;

    bool hide = false;

    auto OnExit = [&]()->MulNX::Hook::Then {
        if (hide) {
            pDrawingData->pSoftwareCommandList->QueueCallback(&this->pRendCtrlAPI->AT2RT_blockDepth);
            pDrawingData->pSoftwareCommandList->QueueCallback(&this->pRendCtrlAPI->AT2RT_blockColor);
        }
        auto pRawFunc = (SceneSystem::DrawSceneData_t)hk->pMaybeRawFunc;
        pRawFunc(pDrawingData, pSceneData);
        this->pDrawCurrentPrimitives(pDrawingData);
        if (hide) {
            pDrawingData->pSoftwareCommandList->QueueCallback(&this->pRendCtrlAPI->AT2RT_unblockDepth);
            pDrawingData->pSoftwareCommandList->QueueCallback(&this->pRendCtrlAPI->AT2RT_unblockColor);
        }
        return MulNX::Hook::Then::Return;
        };
    if (!pSceneData)return OnExit();
    if (!pSceneData->material)return OnExit();
    const char* matName = pSceneData->material->GetName();
    hide = hide || this->pCloudController->NeedHide(matName);

    return OnExit();
}

MulNX::Hook::Then RendCtrlCenter::OnCommit(MulNX::Hook* hk, RegContext* ctx) {
    auto& pList = *(CS2::SoftwareCommandList**)(&ctx->rcx);
    if (pList == this->pLastListBeforePanorama) {
        this->pLastListBeforePanorama = nullptr;
        pList->QueueCallback(&this->pCSReShadeController->AT2RT_setPending);
    }
    return MulNX::Hook::Then::Continue;
}

MulNX::Hook::Then RendCtrlCenter::OnCreateRenderContextPtr1_With_Fmt_LayerClear(MulNX::Hook* hk, RegContext* ctx) {
    auto pViewName = *hk->GetStackParam<const char*>(ctx, 4);
    auto pViewPass = *hk->GetStackParam<const char*>(ctx, 5);
    auto& pList = *(CS2::SoftwareCommandList**)(ctx->rax);

    if (strcmp(pViewName, "Player 0") == 0 && strcmp(pViewPass, "Clear Color Depth Stencil") == 0) {
        pList->QueueCallback(&this->pCSReShadeController->AT2RT_setWaitDSV);
    }

    return MulNX::Hook::Then::Continue;
}

MulNX::Hook::Then RendCtrlCenter::OnCreateRenderContextPtr2_With_UpdateBuffers(MulNX::Hook* hk, RegContext* ctx) {

    return MulNX::Hook::Then::Continue;
}