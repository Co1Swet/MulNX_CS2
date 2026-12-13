#include "Outros.hpp"
#include <Intro/Bases.hpp>
#include <Support/EntityListScanner/EntityListScanner.hpp>
#include "MiniMap/MiniMap.hpp"
#include "VirtualUser/VirtualUser.hpp"
#include "GameCfgManager/GameCfgManager.hpp"
#include "GameSettingsManager/GameSettingsManager.hpp"
#include "HSI/HSI.hpp"
#include "AutoCfgLoad/AutoCfgLoad.hpp"
#ifdef _DEBUG
#include "CS2Test/CS2Test.hpp"
#endif

using MulNX::Core::CreateModule;

MulNX::Core::ModuleManager& CreateCS2OutroModules(MulNX::Core::ModuleManager& manager) {
    manager
        | CreateModule<MiniMap>
        | CreateModule<VirtualUser>
        | CreateModule<GameCfgManager>
        | CreateModule<GameSettingsManager>
        | CreateModule<HSI>
        | CreateModule<AutoCfgLoad>
        ;
    return manager;
}

MulNX::Core::ModuleManager& CreateCS2MiscModules(MulNX::Core::ModuleManager& manager) {
    manager
        | CreateModule<EntityListScanner>
#ifdef _DEBUG
        | CreateModule<CS2Test>
#endif
        ;
    return manager;
}
