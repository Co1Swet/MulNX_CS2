#pragma once
#include <Feature/Model/SkinController/SkinController.hpp>
#include <Mirror/CCStrike15ItemSystem/CCStrike15ItemSystem.hpp>

class SkinModelFixer final :public CSModule<SkinModelFixer> {
    CCStrike15ItemSystem* pCCStrike15ItemSystem = nullptr;
    SkinController::CEconItemView_GetPaintKit_t pGetPaintKit = nullptr;

    using UpdateMeshGroupMask_t = void(*)(CS2::CSkeletonInstance* skeletonInstance, uint64_t meshGroupMask);
    UpdateMeshGroupMask_t pUpdateMeshGroupMask = nullptr;

    std::unique_ptr<tks::Hook> hkUpdateMeshGroupMask = nullptr;
    std::unique_ptr<tks::Hook> hkNetUpdateMeshGroupMask = nullptr;
    std::unique_ptr<tks::Hook> hkRegenerateWeaponSkins = nullptr;

    std::optional<bool> UseLegacyModel(CS2::C_CSWeaponBase* pWeapon);
    tks::Hook::Then OnUpdateMeshGroupMask(tks::Hook* hk, RegContext* ctx);
    tks::Hook::Then OnNetUpdateMeshGroupMask(tks::Hook* hk, RegContext* ctx);
    tks::Hook::Then OnRegenerateWeaponSkins(tks::Hook* hk, RegContext* ctx);

    void CheckHudWeaponMesh(CS2::C_CSPlayerPawn* pPawn);

    bool Init()override;
};