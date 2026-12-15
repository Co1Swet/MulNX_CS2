#pragma once
#include <Intro/Intros.hpp>

class ParticleManager final :public CSModule<ParticleManager> {
    using GetParticleManager_t = void* (*)();
    using CreateParticle_t = int* (*)(void*, int*, const char*, int, int64_t, int64_t, int64_t, int64_t);
    using UpdateParticle_t = void (*)(void*, int, int, void*, int);
    using DestroyParticle_t = void(*)(void*, int, char, char);
    using ReleaseIndex_t = void(*)(void*, int);
    GetParticleManager_t pFuncGet = nullptr;
    CreateParticle_t pFuncCreateParticle = nullptr;
    UpdateParticle_t pFuncUpdateParticle = nullptr;
    DestroyParticle_t pDestroyParticle = nullptr;

    using BindTrail_t = bool(*)(void* mgr, int idx, unsigned int command, int64_t handle);
    BindTrail_t pFuncBindTrail = nullptr;

    bool Init()override;
public:
    class HandleParticle {
        int idx = -1;
    public:
        HandleParticle() = default;
        explicit HandleParticle(int i) : idx(i) {}

        HandleParticle(const HandleParticle&) = delete;
        HandleParticle& operator=(const HandleParticle&) = delete;
        HandleParticle(HandleParticle&& other) noexcept {
            std::swap(idx, other.idx);
        }
        HandleParticle& operator=(HandleParticle&& other) noexcept {
            std::swap(idx, other.idx);
            return *this;
        }

        ~HandleParticle() {
            if (this->idx == -1)return;
            //ins->DestroyParticle(this->idx);
            ins->ReleaseIndex(this->idx);
        }

        void SetIndex(int idx) {
            if (this->idx) {
                //ins->DestroyParticle(this->idx);
                ins->ReleaseIndex(this->idx);
            }
            this->idx = idx;
        }
        bool Valid()const { return this->idx != -1; }
        void Update(int cp, void* pData, int arg5) {
            if (this->idx == -1)return;
            ins->UpdateParticle(this->idx, cp, pData, arg5);
        }
    };
    
    int* CreateParticle(int* pOutIndex, const char* pszParticlePath, int arg4, int64_t arg5, int64_t arg6, int64_t arg7, int64_t arg8);
    HandleParticle CreateParticleHandle(const char* pszParticlePath, int arg4, int64_t arg5, int64_t arg6, int64_t arg7, int64_t arg8);
    void UpdateParticle(int idx, int cp, void* pData, int arg5);
    bool BindTrail(int idx, unsigned int cp, int64_t handle);
    void DestroyParticle(int idx, bool a2 = true, bool a3 = true);
    void ReleaseIndex(int idx);
};