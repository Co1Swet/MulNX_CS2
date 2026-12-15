#include "HookEntitySystem.hpp"

using AddEntity_t = void* (*)(void*, CS2::C_BaseEntity*, CS2::CBaseHandle);
using RemoveEntity_t = void* (*)(void*, CS2::C_BaseEntity*, CS2::CBaseHandle);

bool HookEntitySystem::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](auto&&...) {
        auto pAddEntity = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Entity::Func_AddEntity).Data();
        ins->hkAddEntity = MulNX::Hook::Create(pAddEntity, [](MulNX::Hook* hk, RegContext* ctx) {
            auto pThis = (void*)ctx->rcx;
            auto pEntity = (CS2::C_BaseEntity*)ctx->rdx;
            auto pHandle = (CS2::CBaseHandle*)&(ctx->r8);

            MulNX::Message msg("Hook/AddEntity"_hash);
            auto&& [pMsgEntity, hMsgEntity] = msg.Access<CS2::C_BaseEntity*, CS2::CBaseHandle>();
            pMsgEntity = pEntity;
            hMsgEntity = *pHandle;

            // 先调用原函数，确保实体已被添加到系统中，相关数据已初始化
            auto r = reinterpret_cast<AddEntity_t>(hk->pMaybeRawFunc)(pThis, pEntity, *pHandle);
            ctx->rax = reinterpret_cast<uint64_t>(r);

            ins->PublishSync(msg);
            
            return MulNX::Hook::Then::Return;
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkAddEntity, "AddEntity");

        auto pRemoveEntity = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Entity::Func_RemoveEntity).Data();
        ins->hkRemoveEntity = MulNX::Hook::Create(pRemoveEntity, [](MulNX::Hook* hk, RegContext* ctx) {
            MulNX::Message msg("Hook/RemoveEntity"_hash);
            auto&& [pEntity] = msg.Access<CS2::C_BaseEntity*>();
            pEntity = (CS2::C_BaseEntity*)(ctx->rdx);
            ins->PublishSync(msg);
            return MulNX::Hook::Then::Continue;
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkRemoveEntity, "RemoveEntity");
        });

    return true;
}