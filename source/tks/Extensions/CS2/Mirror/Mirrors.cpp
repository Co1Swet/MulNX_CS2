#include "Mirrors.hpp"
#include <Intro/Bases.hpp>
#include "CS2Hash/CS2Hash.hpp"
#include "ParticleManager/ParticleManager.hpp"
#include "MaterialSystem/MaterialSystem.hpp"
#include "SceneSystem/SceneSystem.hpp"
#include "ResourceSystem/ResourceSystem.hpp"
#include "ParticleSystemMgr/ParticleSystemMgr.hpp"
#include "VFileSystem/VFileSystem.hpp"
#include "CSDemoController/CSDemoController.hpp"
#include "CCStrike15ItemSystem/CCStrike15ItemSystem.hpp"
#include "CSInventoryManager/CSInventoryManager.hpp"
#include "ResponseSystemMgr/ResponseSystemMgr.hpp"
#include "Physics/Physics.hpp"

using tks::Framework::CreateModule;

tks::Framework::ModuleManager& CreateCS2MirrorModules(tks::Framework::ModuleManager& manager) {
    manager
        | CreateModule<CS2Hash>
        | CreateModule<ParticleManager>
        | CreateModule<MaterialSystem>
        | CreateModule<SceneSystem>
        | CreateModule<ResourceSystem>
        | CreateModule<ParticleSystemMgr>
        | CreateModule<VFileSystem>
        | CreateModule<CSDemoController>
        | CreateModule<CCStrike15ItemSystem>
        | CreateModule<CSInventoryManager>
        | CreateModule<ResponseSystemMgr>
        | CreateModule<Physics>
        ;
    return manager;
}
