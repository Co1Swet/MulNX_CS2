#pragma once
#include <Intro/CSModuleBase.hpp>

class HookEntitySystem final :public CSModule<HookEntitySystem> {
    std::unique_ptr<tks::Hook> hkAddEntity = nullptr;
    std::unique_ptr<tks::Hook> hkRemoveEntity = nullptr;
public:
    bool Init()override;
};