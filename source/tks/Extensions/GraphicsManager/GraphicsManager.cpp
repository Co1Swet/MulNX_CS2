#include "GraphicsManager.hpp"

bool MulNX::GraphicsManager::Init() {

    this->SubscribeSync("Hook/Present", [](auto&&...) {
        if (ins->refBackBufferView) return;
        ComPtr<ID3D11Texture2D> buf = nullptr;
        ins->pSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&buf);
        if (!buf) return;
        ins->pd3dDevice->CreateRenderTargetView(
            buf.Get(), nullptr, ins->refBackBufferView.GetAddressOf());
        });

    this->SubscribeSync("Hook/IDXGISwapChain/ResizeBuffers/Pre", [](auto&&...) {
        ins->refBackBufferView = nullptr;
        });

    return true;
}