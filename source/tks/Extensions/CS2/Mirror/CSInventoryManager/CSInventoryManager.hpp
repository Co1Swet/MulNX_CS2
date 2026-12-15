#pragma once
#include <Intro/CSModuleBase.hpp>
#include <Game/tree/Econ.hpp>

class CSInventoryManager final :public CSModule<CSInventoryManager> {
    class GameCSInventoryManager;
    using Get_t = GameCSInventoryManager * (*)();
    Get_t pGet = nullptr;

    using FindEconItemViewByDefinitionIndex_t = CS2::C_EconItemView* (*)(GameCSInventoryManager* a1, int16_t defIndex, int n8, uint8_t n8_1);
    FindEconItemViewByDefinitionIndex_t pFindEconItemViewByDefinitionIndex = nullptr;

    bool Init()override;
public:
    CS2::C_EconItemView* FindEconItemViewByDefinitionIndex(int16_t defIndex, int unk2 = 0, uint8_t unk3 = 0);
};