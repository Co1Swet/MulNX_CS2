#pragma once
#include <Intro/CSModuleBase.hpp>
#include <tks/Extensions/GraphicsManager/GraphicsManager.hpp>
#include <tks/Utils/MemInsights/RetEditor/RetEditor.hpp>

class HookD3D11 final : public tks::Module<HookD3D11>, public HookMixin<HookD3D11> {
    tks::Memory::DllModule rendersystemdx11{};
    tks::GraphicsManager* pGraphicsManager = nullptr;
    std::atomic<bool> needUpdate = true;

    // ClearDepthStencilView 钩子（清空前偷深度）
    std::unique_ptr<tks::Hook> hkClearDepthStencilView{};
    // Present 钩子
    std::unique_ptr<tks::Hook> hkPosCallPresent{};
    tks::Hook::Then D3D11Init(tks::Hook* hk, RegContext* ctx);
    tks::Hook::Then HandleOnPresent(tks::Hook* hk, RegContext* ctx);
    // ResizeBuffers 钩子
    std::unique_ptr<tks::Hook> hkResizeBuffers{};
    tks::Hook::Then HandleOnResizeBuffers(tks::Hook* hk, RegContext* ctx);

    void UpdateRenderXY(IDXGISwapChain* pSwapChain);
    void HookD3D11DeviceAndContext();
    void HookD3D11SwapChain(IDXGISwapChain* pSwapChain);

    bool Init()override;
};