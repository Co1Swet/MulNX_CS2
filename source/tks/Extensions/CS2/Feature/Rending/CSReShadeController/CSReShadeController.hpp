#pragma once
#include <Mirror/SceneSystem/SceneSystem.hpp>
#include <tks/Extensions/CSReShadeBridge/ICSReShadeBridge.hpp>

class CSReShadeController final :public CSModule<CSReShadeController> {
    std::atomic<ICSReShadeBridge*> pCSReShadeBridge = nullptr;

    enum class PanoramaRend {
        Idle,
        Pending,
        Fired
    };
    PanoramaRend RT_ePanoramaRend = PanoramaRend::Idle;

    bool RT_bWaitForMainPassDSV = false;
    ComPtr<ID3D11RenderTargetView> pSavedRTV = nullptr;
    ComPtr<ID3D11DepthStencilView> pSavedDSV = nullptr;

    using OMSetRenderTargets_t = void(STDMETHODCALLTYPE*)(
        ID3D11DeviceContext* This,
        UINT NumViews,
        ID3D11RenderTargetView* const* ppRenderTargetViews,
        ID3D11DepthStencilView* pDepthStencilView);
    
    std::unique_ptr<tks::Hook> hkOMSetRenderTargets = nullptr;

    void Menu()const;
    bool Init()override;
    void ProcessMsg(tks::Message& msg);

    void InitInterface();

    tks::Hook::Then OnOMSetRenderTargets(tks::Hook* hk, RegContext* ctx);
    void BeforeRendPanorama(ID3D11DeviceContext* pD3D11Ctx);

    class AT2RT_SetPending final :public CS2::IRenderThreadCallback {
        void OnCallback(void)override { ins->RT_ePanoramaRend = PanoramaRend::Pending; }
    };
    class AT2RT_SetIdle final :public CS2::IRenderThreadCallback {
        void OnCallback(void)override { ins->RT_ePanoramaRend = PanoramaRend::Idle; }
    };
    class AT2RT_SetWaitDSV final :public CS2::IRenderThreadCallback {
        void OnCallback(void)override { ins->RT_bWaitForMainPassDSV = true; }
    };
public:
    inline bool IsConnnect()const {
        return this->pCSReShadeBridge.load(std::memory_order_acquire) != nullptr;
    }
    
    AT2RT_SetPending AT2RT_setPending{};
    AT2RT_SetIdle AT2RT_setIdle{};
    AT2RT_SetWaitDSV AT2RT_setWaitDSV{};
};
