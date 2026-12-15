#include "CSInventoryManager.hpp"

bool CSInventoryManager::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](auto&&...) {
        ins->pGet = (Get_t)ins->CS2->client.GetTextRegion()
            .FindRegion(CS2::Signatures::Econ::CSInventoryManager::Pos_Call_Get).TryGetCallTarget();
        ins->pFindEconItemViewByDefinitionIndex = (FindEconItemViewByDefinitionIndex_t)ins->CS2->client.GetTextRegion()
            .FindRegion(CS2::Signatures::Econ::CSInventoryManager::FindEconItemViewByDefinitionIndex).Data();
        });

    return true;
}
CS2::C_EconItemView* CSInventoryManager::FindEconItemViewByDefinitionIndex(int16_t defIndex, int unk2, uint8_t unk3) {
    auto pGame = this->pGet();
    if (!pGame)return nullptr;
    return this->pFindEconItemViewByDefinitionIndex(pGame, defIndex, unk2, unk3);
}