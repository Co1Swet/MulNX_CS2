#include "MapRemaps.hpp"
#include <Intro/Bases.hpp>
#include "MapState/MapState.hpp"
#include "MapProto/MapProto.hpp"
#include "MapKeyValues/MapKeyValues.hpp"
#include "MapManifest/MapManifest.hpp"
#include "MapResource/MapResource.hpp"

using MulNX::Core::CreateModule;

MulNX::Core::ModuleManager& CreateCS2MapRemapModules(MulNX::Core::ModuleManager& manager) {
    manager
        | CreateModule<MapState>
        | CreateModule<MapProto>
        | CreateModule<MapKeyValues>
        | CreateModule<MapManifest>
        | CreateModule<MapResource>
        ;
    return manager;
}
