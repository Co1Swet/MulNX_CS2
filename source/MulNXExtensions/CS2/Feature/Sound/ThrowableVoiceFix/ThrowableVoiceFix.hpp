#pragma once
#include <Intro/CSModuleBase.hpp>
#include <Mirror/CSInventoryManager/CSInventoryManager.hpp>
#include <Mirror/ResponseSystemMgr/ResponseSystemMgr.hpp>

class ThrowableVoiceFix final :public CSModule<ThrowableVoiceFix> {
    CSInventoryManager* pCSInventoryManager = nullptr;
    ResponseSystemMgr* pResponseSystemMgr = nullptr;
    
    bool Init()override;
};