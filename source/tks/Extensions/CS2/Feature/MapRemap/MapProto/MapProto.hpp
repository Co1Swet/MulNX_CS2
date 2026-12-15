#pragma once
#include <Feature/MapRemap/MapState/MapState.hpp>

class MapProto final :public CSModule<MapProto>, public RemapMixin<MapProto> {
    std::unique_ptr<tks::Hook> hkCDemoFileHeader_PraseString = nullptr;
    std::unique_ptr<tks::Hook> hkCNETMsg_SpawnGroup_Load_PraseString = nullptr;
    std::unique_ptr<tks::Hook> hkCSVCMsg_ServerInfo_PraseString = nullptr;
    std::unique_ptr<tks::Hook> hkCSVCMsg_ClearAllStringTables_PraseString = nullptr;
    std::unique_ptr<tks::Hook> hkCSVCMsg_GameSessionConfiguration_PraseString = nullptr;
    bool Init()override;
    void OnEngine2Load(tks::Memory::Region& textRegion);
};