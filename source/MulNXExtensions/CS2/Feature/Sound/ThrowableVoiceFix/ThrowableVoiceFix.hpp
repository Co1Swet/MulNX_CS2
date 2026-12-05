#pragma once
#include <Intro/CSModuleBase.hpp>
#include <Mirror/CSInventoryManager/CSInventoryManager.hpp>

class ThrowableVoiceFix final :public CSModule<ThrowableVoiceFix> {
    CSInventoryManager* pCSInventoryManager = nullptr;
    
    bool Init()override;
};