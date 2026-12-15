#include "SkinModelFixer.hpp"
#include <Game/tree/Econ.hpp>

bool SkinModelFixer::Init() {
    this->pCCStrike15ItemSystem = this->FindModule<CCStrike15ItemSystem>();

    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](auto&&...) {
        ins->pGetPaintKit = ins->FindModule<SkinController>()->pGetPaintKit;

        ins->pUpdateMeshGroupMask = (UpdateMeshGroupMask_t)ins->CS2->client.GetTextRegion()
            .FindRegion(CS2::Signatures::Econ::CSkeletonInstance::UpdateMeshGroupMask).Data();
        ins->hkUpdateMeshGroupMask = tks::Hook::Create((uint8_t*)ins->pUpdateMeshGroupMask, [](tks::Hook* hk, RegContext* ctx) {
            try {
                return ins->OnUpdateMeshGroupMask(hk, ctx);
            }
            catch (const tks::Exception& e) {
                ins->LogError(e);
            }
            return tks::Hook::Then::Continue;
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkUpdateMeshGroupMask, "UpdateMeshGroupMask");

        auto tNetUpdateMeshGroupMask = ins->CS2->client.GetTextRegion()
            .FindRegion(CS2::Signatures::Econ::CSkeletonInstance::CModelState::NetUpdateMeshGroupMask).Data();
        ins->hkNetUpdateMeshGroupMask = tks::Hook::Create(tNetUpdateMeshGroupMask, [](tks::Hook* hk, RegContext* ctx) {
            try {
                return ins->OnNetUpdateMeshGroupMask(hk, ctx);
            }
            catch (const tks::Exception& e) {
                ins->LogError(e);
            }
            return tks::Hook::Then::Continue;
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkNetUpdateMeshGroupMask, "NetUpdateMeshGroupMask");

        auto tRegenerateWeaponSkins = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Econ::RegenerateWeaponSkins).Data();
        ins->hkRegenerateWeaponSkins = tks::Hook::Create(tRegenerateWeaponSkins, [](tks::Hook* hk, RegContext* ctx) {
            try {
                return ins->OnRegenerateWeaponSkins(hk, ctx);
            }
            catch (const tks::Exception& e) {
                ins->LogError(e);
            }
            return tks::Hook::Then::Continue;
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkRegenerateWeaponSkins, "RegenerateWeaponSkins");
        });

    return true;
}
std::optional<bool> SkinModelFixer::UseLegacyModel(CS2::C_CSWeaponBase* pWeapon) {
    auto pAttributeContainer = pWeapon->m_AttributeManager();
    auto pItem = pAttributeContainer->m_Item();
    auto index = this->pGetPaintKit(pItem);
    auto def = this->pCCStrike15ItemSystem->FindPaintDefByIndex(index);
    if (!def)return std::nullopt;
    if (def->m_bUseLegacyModel) {
        return true;
    }
    else {
        return false;
    }
}
tks::Hook::Then SkinModelFixer::OnUpdateMeshGroupMask(tks::Hook* hk, RegContext* ctx) {
    auto pS = (CS2::CSkeletonInstance*)ctx->rcx;
    auto pEntity = tks::MRead(pS->m_pOwner());
    auto name = pEntity->GetEntityClassName();
    if (std::string_view(name) != "cs2_hudmodel_weapon")return tks::Hook::Then::Continue;
    auto hWeapon = tks::MRead(pEntity->m_hOwnerEntity());
    auto pWeapon = this->CS2Entitys->GetBaseEntityFromHandle(hWeapon)->As<CS2::C_CSWeaponBase>();
    auto o = this->UseLegacyModel(pWeapon);
    if (!o.has_value())return tks::Hook::Then::Continue;
    if (*o) {
        ctx->rdx = 2;
    }
    else {
        ctx->rdx = 1;
    }
    return tks::Hook::Then::Continue;
}
tks::Hook::Then SkinModelFixer::OnNetUpdateMeshGroupMask(tks::Hook* hk, RegContext* ctx) {
    auto pModelState = (CS2::CModelState*)ctx->rcx;
    auto pWeaponSkeletonInstance = pModelState->GetOwner();
    auto pWeapon = tks::MRead(pWeaponSkeletonInstance->m_pOwner())->As<CS2::C_CSWeaponBase>();
    auto name = pWeapon->GetEntityClassName();
    if (!name)return tks::Hook::Then::Continue;
    if (!std::string_view(name).starts_with("weapon_"))return tks::Hook::Then::Continue;

    auto h = tks::MRead(pWeapon->m_hOwnerEntity());
    auto pEntity = this->CS2Entitys->GetBaseEntityFromHandle(h)->As<CS2::C_CSPlayerPawn>();
    if (pEntity) {
        this->CheckHudWeaponMesh(pEntity);
    }

    auto o = this->UseLegacyModel(pWeapon);
    if (!o.has_value())return tks::Hook::Then::Continue;
    uint64_t mask;
    if (*o) {
        mask = 2;
    }
    else {
        mask = 1;
    }
    using NetUpdateMeshGroupMask_t = void(*)(CS2::CModelState*, uint64_t*);
    reinterpret_cast<NetUpdateMeshGroupMask_t>(hk->pMaybeRawFunc)(pModelState, &mask);
    return tks::Hook::Then::Return;
}
tks::Hook::Then SkinModelFixer::OnRegenerateWeaponSkins(tks::Hook* hk, RegContext* ctx) {
    for (int i = 0;i < 64;++i) {
        auto pCtrl = this->CS2Entitys->GetBaseEntity(i)->As<CS2::CCSPlayerController>();
        if (!pCtrl || !pCtrl->IsPlayerController())continue;
        auto hPawn = tks::MRead(pCtrl->m_hPawn());
        auto pPawn = this->CS2Entitys->GetBaseEntityFromHandle(hPawn)->As<CS2::C_CSPlayerPawn>();
        if (!pPawn || !pPawn->IsPlayerPawn())continue;
        this->CheckHudWeaponMesh(pPawn);
    }
    return tks::Hook::Then::Continue;
}
void SkinModelFixer::CheckHudWeaponMesh(CS2::C_CSPlayerPawn* pPawn) {
    auto hHudModelArms = tks::MRead(pPawn->m_hHudModelArms());
    auto pArmsEntity = this->CS2Entitys->GetBaseEntityFromHandle(hHudModelArms);
    if (!pArmsEntity)return;

    auto pArmsSkel = static_cast<CS2::CSkeletonInstance*>(tks::MRead(pArmsEntity->pGameSceneNode()));
    if (!pArmsSkel)return;

    CS2::C_BaseEntity* pHudWeaponEntity = nullptr;
    CS2::CSkeletonInstance* pHudWeaponSkel = nullptr;

    for (auto pChild = tks::MRead(pArmsSkel->m_pChild());
        pChild != nullptr;
        pChild = tks::MRead(pChild->m_pNextSibling())) {

        auto pOwner = tks::MRead(pChild->m_pOwner());
        if (!pOwner)continue;
        auto name = pOwner->GetEntityClassName();
        if (name && std::string_view(name) == "cs2_hudmodel_weapon") {
            pHudWeaponEntity = pOwner;
            pHudWeaponSkel = static_cast<CS2::CSkeletonInstance*>(pChild);
            break;
        }
    }
    if (!pHudWeaponSkel || !pHudWeaponEntity)return;

    auto hWorldWeapon = tks::MRead(pHudWeaponEntity->m_hOwnerEntity());
    auto pWorldWeapon = this->CS2Entitys->GetBaseEntityFromHandle(hWorldWeapon);
    if (!pWorldWeapon)return;

    auto pWorldSkel = static_cast<CS2::CSkeletonInstance*>(tks::MRead(pWorldWeapon->pGameSceneNode()));
    if (!pWorldSkel)return;

    auto* pWorldModelState = pWorldSkel->m_modelState();
    auto ppWorldModel = pWorldModelState->m_hModel();

    if (tks::MRead(&ppWorldModel->binding) == nullptr)return;

    auto* pHudModelState = pHudWeaponSkel->m_modelState();
    auto* pWorldMS = pWorldSkel->m_modelState();

    uint64_t worldMask = tks::MRead(pWorldMS->m_MeshGroupMask());
    if (tks::MRead(pHudModelState->m_MeshGroupMask()) == worldMask)return;
    this->pUpdateMeshGroupMask(pHudWeaponSkel, worldMask);
}