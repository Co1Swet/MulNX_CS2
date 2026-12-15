#pragma once
#include <Mirror/SceneSystem/SceneSystem.hpp>
#include <tks/Extensions/GraphicsManager/GraphicsManager.hpp>

class RendCtrlAPI final :public CSModule<RendCtrlAPI> {
    tks::GraphicsManager* pGraphicsManager = nullptr;
    // -------------------------------------------------------
    ComPtr<ID3D11BlendState> RT_pBSNoDraw = nullptr;
    std::unique_ptr<tks::Hook> hkOMSetBlendState = nullptr;
    using OMSetBlendState_t = void(*)(ID3D11DeviceContext*, ID3D11BlendState*, const FLOAT*, UINT);
    OMSetBlendState_t pRawOMSetBlendState = nullptr;

    bool RT_bBlockColor = false;
    ComPtr<ID3D11BlendState> pSavedBlendState = nullptr;
    FLOAT savedBlendFactor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    UINT savedSampleMask = 0xffffffff;
    tks::Hook::Then RT_OnOMSetBlendState(tks::Hook* hk, RegContext* ctx);
    void RT_BlockColor();
    void RT_UnblockColor();
    // --------------------------------------------------------------------------------
    ComPtr<ID3D11DepthStencilState> RT_pDSSNoDrawDepth = nullptr;
    std::unique_ptr<tks::Hook> hkOMSetDepthStencilState = nullptr;
    using OMSetDepthStencilState_t = void(*)(ID3D11DeviceContext*, ID3D11DepthStencilState*, UINT);
    OMSetDepthStencilState_t pRawOMSetDepthStencilState = nullptr;

    bool RT_bBlockDepth = false;
    ComPtr<ID3D11DepthStencilState> pSavedDepthStencilState = nullptr;
    UINT savedStencilRef = 0;
    tks::Hook::Then RT_OnOMSetDepthStencilState(tks::Hook* hk, RegContext* ctx);
    void RT_BlockDepth();
    void RT_UnblockDepth();

    bool Init()override;

    class AT2RT_BlockColor final :public CS2::IRenderThreadCallback {
        RendCtrlAPI* pThis;
        void OnCallback(void)override { pThis->RT_BlockColor(); }
    public:
        AT2RT_BlockColor(RendCtrlAPI* pThis) :pThis(pThis) {}
    };
    class AT2RT_UnblockColor final :public CS2::IRenderThreadCallback {
        RendCtrlAPI* pThis;
        void OnCallback(void)override { pThis->RT_UnblockColor(); }
    public:
        AT2RT_UnblockColor(RendCtrlAPI* pThis) :pThis(pThis) {}
    };
    class AT2RT_BlockDepth final :public CS2::IRenderThreadCallback {
        RendCtrlAPI* pThis;
        void OnCallback(void)override { pThis->RT_BlockDepth(); }
    public:
        AT2RT_BlockDepth(RendCtrlAPI* pThis) :pThis(pThis) {}
    };
    class AT2RT_UnblockDepth final :public CS2::IRenderThreadCallback {
        RendCtrlAPI* pThis;
        void OnCallback(void)override { pThis->RT_UnblockDepth(); }
    public:
        AT2RT_UnblockDepth(RendCtrlAPI* pThis) :pThis(pThis) {}
    };
public:
    AT2RT_BlockColor AT2RT_blockColor{ this };
    AT2RT_UnblockColor AT2RT_unblockColor{ this };
    
    AT2RT_BlockDepth AT2RT_blockDepth{ this };
    AT2RT_UnblockDepth AT2RT_unblockDepth{ this };
};