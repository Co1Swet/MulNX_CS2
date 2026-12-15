#pragma once
#include <Intro/Intros.hpp>

class MapResource final :public CSModule<MapResource> {
    std::unique_ptr<tks::Hook> hkFunc_RequestResourceByHash = nullptr;
    
    bool Init()override;
};