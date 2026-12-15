#include "MapKeyValues.hpp"

bool MapKeyValues::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](auto&&...) {
        auto textRegion = ins->CS2->client.GetTextRegion();
        ins->OnClientLoad(textRegion);
        });

    return true;
}

void MapKeyValues::OnClientLoad(tks::Memory::Region& textRegion) {
    auto target = textRegion.FindRegion(CS2::Signatures::MapRemap::Pos_MapKVReaded).Data();
    this->hkPos_MapKVReaded = tks::Hook::Create(target, [](tks::Hook* hk, RegContext* ctx) {
        auto pKeyValues = reinterpret_cast<CS2::KeyValues*>(ctx->rbp);
        auto key = pKeyValues->FindKey("map");
        if (!key)return tks::Hook::Then::Continue;
        auto name = key->Internal_GetString();
        auto remapInfo = ins->pMapState->GetRemapInfo(name);
        if (!remapInfo)return tks::Hook::Then::Continue;
        uint64_t pGSC = (uint64_t)ctx->rdi;
        // 在根 KeyValues上SetString
        pKeyValues->SetString("map", remapInfo->targetMapName.c_str());
        pKeyValues->SetString("levelname", remapInfo->targetMapName.c_str());
        ins->LogInfo(std::format("KeyValues键map levelname值修改为：{}", remapInfo->targetMapName.c_str()));
        return tks::Hook::Then::Continue;
        }, true) | value_or_throw;
    this->RegisterAttachHook(this->hkPos_MapKVReaded, "Pos_MapKVReaded");
}