#include "CSInventoryManager.hpp"

bool CSInventoryManager::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [this](auto&&...) {
        this->pGet = (Get_t)this->CS2->client.GetTextRegion()
            .FindRegion(CS2::Signatures::Econ::CSInventoryManager::Pos_Call_Get).TryGetCallTarget();
        this->pFindEconItemViewByDefinitionIndex = (FindEconItemViewByDefinitionIndex_t)this->CS2->client.GetTextRegion()
            .FindRegion(CS2::Signatures::Econ::CSInventoryManager::FindEconItemViewByDefinitionIndex).Data();
        });

    return true;
}
CS2::C_EconItemView* CSInventoryManager::FindEconItemViewByDefinitionIndex(int16_t defIndex, int unk2, uint8_t unk3) {
    auto pGame = this->pGet();
    if (!pGame)return nullptr;
    return this->pFindEconItemViewByDefinitionIndex(pGame, defIndex, unk2, unk3);
}