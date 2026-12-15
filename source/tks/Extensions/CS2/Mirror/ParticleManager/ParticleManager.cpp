#include "ParticleManager.hpp"

bool ParticleManager::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](MulNX::Message& msg) {
        ins->pFuncGet = (GetParticleManager_t)ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Particle::Func_ParticleManager_Get).Data();
        ins->pFuncCreateParticle = (CreateParticle_t)ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Particle::Func_ParticleManager_CreateParticle).Data();
        ins->pFuncUpdateParticle = (UpdateParticle_t)ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Particle::Func_ParticleManager_UpdateParticle).Data();
        ins->pDestroyParticle = (DestroyParticle_t)ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Particle::Func_ParticleManager_DestroyParticle).Data();
        ins->pFuncBindTrail = (BindTrail_t)ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::Particle::Func_BindTrail).Data();
        });

    return true;
}

int* ParticleManager::CreateParticle(int* pOutIndex, const char* pszParticlePath, int arg4, int64_t arg5, int64_t arg6, int64_t arg7, int64_t arg8) {
    auto* pRaw = this->pFuncGet();
    if (!pRaw)return nullptr;
    return this->pFuncCreateParticle(pRaw, pOutIndex, pszParticlePath, arg4, arg5, arg6, arg7, arg8);
}
ParticleManager::HandleParticle ParticleManager::CreateParticleHandle(const char* pszParticlePath, int arg4, int64_t arg5, int64_t arg6, int64_t arg7, int64_t arg8) {
    HandleParticle hParticle{};
    int idx = 0;
    auto r = this->CreateParticle(&idx, pszParticlePath, arg4, arg5, arg6, arg7, arg8);
    if (!r || idx == 0 || idx == -1) {
        this->ReleaseIndex(idx);
        return hParticle;
    }
    hParticle.SetIndex(idx);
    return hParticle;
}
void ParticleManager::UpdateParticle(int idx, int cp, void* pData, int arg5) {
    auto* pRaw = this->pFuncGet();
    if (!pRaw)return;
    return this->pFuncUpdateParticle(pRaw, idx, cp, pData, arg5);
}
bool ParticleManager::BindTrail(int idx, unsigned int cp, int64_t handle) {
    auto* pRaw = this->pFuncGet();
    if (!pRaw)return false;
    return this->pFuncBindTrail(pRaw, idx, cp, handle);
}
void ParticleManager::DestroyParticle(int idx, bool a2, bool a3) {
    auto* pRaw = this->pFuncGet();
    if (!pRaw)return;
    return this->pDestroyParticle(this, idx, a2, a3);
}
void ParticleManager::ReleaseIndex(int idx) {
    auto* pRaw = this->pFuncGet();
    if (!pRaw)return;
    return IVClass::Assume(pRaw)->GetVFunc<void(int)>(3)(idx);
}