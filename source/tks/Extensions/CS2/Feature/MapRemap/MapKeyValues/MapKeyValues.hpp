#pragma once
#include <Feature/MapRemap/MapState/MapState.hpp>

class MapKeyValues final :public CSModule<MapKeyValues>, public RemapMixin<MapKeyValues> {
    std::unique_ptr<tks::Hook> hkPos_MapKVReaded = nullptr;
    bool Init()override;
    void OnClientLoad(tks::Memory::Region& textRegion);
};