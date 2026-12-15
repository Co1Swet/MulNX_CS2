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

using tks::Framework::CreateModule;

tks::Framework::ModuleManager& CreateCS2OutroModules(tks::Framework::ModuleManager& manager) {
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

tks::Framework::ModuleManager& CreateCS2MiscModules(tks::Framework::ModuleManager& manager) {
    manager
        | CreateModule<EntityListScanner>
#ifdef _DEBUG
        | CreateModule<CS2Test>
#endif
        ;
    return manager;
}
