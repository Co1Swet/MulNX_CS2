#include "MaterialSystem.hpp"
#include <tks/ThirdParty/cs2_dumper/interfaces.hpp>

bool MaterialSystem::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/materialsystem2.dll", [](tks::Message& msg) {
        ins->materialsystem2 = tks::Memory::DllModule(L"materialsystem2.dll");
        ins->pGameMaterialSystem = (void*)(ins->materialsystem2.GetBaseAddress() +
            cs2_dumper::interfaces::materialsystem2_dll::VMaterialSystem2_001);
        });
    
    return true;
}

void* MaterialSystem::FindMaterial(CS2::CMaterial2*** out, const char* materialName) {
    using FindMaterial_t = void* (*)(void* This, CS2::CMaterial2*** out, const char* materialName);
    auto pFindMaterial = (FindMaterial_t)IVClass::Assume(this->pGameMaterialSystem)->GetVFuncPtr(14);
    return pFindMaterial(this->pGameMaterialSystem, out, materialName);
}