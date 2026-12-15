#include "MapRemaps.hpp"
#include <Intro/Bases.hpp>
#include "MapState/MapState.hpp"
#include "MapProto/MapProto.hpp"
#include "MapKeyValues/MapKeyValues.hpp"
#include "MapManifest/MapManifest.hpp"
#include "MapResource/MapResource.hpp"

using tks::Framework::CreateModule;

tks::Framework::ModuleManager& CreateCS2MapRemapModules(tks::Framework::ModuleManager& manager) {
    manager
        | CreateModule<MapState>
        | CreateModule<MapProto>
        | CreateModule<MapKeyValues>
        | CreateModule<MapManifest>
        | CreateModule<MapResource>
        ;
    return manager;
}
