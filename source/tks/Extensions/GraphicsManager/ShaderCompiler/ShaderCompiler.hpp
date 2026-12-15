#pragma once
#include <tks/Framework/Framework.hpp>
#include <d3d11.h>

namespace tks {
    class ShaderCompiler final :public tks::Module<ShaderCompiler> {
    public:
        ID3DBlob* vsBlob = nullptr;
        ID3DBlob* psBlob = nullptr;
        bool Init()override;
        void Release();
    };
}