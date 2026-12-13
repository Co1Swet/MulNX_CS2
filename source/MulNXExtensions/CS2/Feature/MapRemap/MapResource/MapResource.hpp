#pragma once
#include <Intro/Intros.hpp>

class MapResource final :public CSModule<MapResource> {
    std::unique_ptr<MulNX::Hook> hkFunc_RequestResourceByHash = nullptr;
    
    bool Init()override;
};