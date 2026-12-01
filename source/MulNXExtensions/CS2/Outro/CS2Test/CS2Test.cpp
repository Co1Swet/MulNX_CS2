#include "CS2Test.hpp"
#include <MulNXUtils/AddressCheck.hpp>
#include <Feature/HUD/HookDamageReport/HookDamageReport.hpp>
#include <unordered_set>
#include <Game/StaticWeapons/StaticWeapons.hpp>
#include <Support/ClientPanorama/ClientPanorama.hpp>
#include <Mirror/ParticleManager/ParticleManager.hpp>
#include <Mirror/CS2Hash/CS2Hash.hpp>
#include <Support/TimeController/TimeController.hpp>

void CS2Test::UI() {
    auto pLocalPawn = this->CS2Entitys->GetLocalPlayerPawnEx();
    if (!pLocalPawn)return;
    auto observerService = MulNX::MRead(pLocalPawn->pObserverServices());
    auto pMode = observerService->iObserverMode();
    auto pLocalController = this->CS2->client.dwLocalPlayerController();
    auto pDamageServices = MulNX::MRead(pLocalController->m_pDamageServices());
    auto pSize = &pDamageServices->m_DamageList.m_nSize;

    uint64_t address = (uint64_t)pSize;
    char buf[32];
    snprintf(buf, sizeof(buf), "0x%016llX", address);

    ImGui::InputText("Address", buf, sizeof(buf),
        ImGuiInputTextFlags_ReadOnly);
}

bool CS2Test::Init() {
    std::thread([]() {
        MessageBoxW(NULL, L"MulNX 注入成功！", L"MulNX", MB_OK | MB_ICONINFORMATION);
        }).detach();

    (*this)
        .SubscribeAsync("Core/Tick30min");

    this->AsyncCommand("playdemo 111");
    this->AsyncCommand("tv_listen_voice_indices -1");

    this->SendUIRoot("MyCS2Test", [this](auto&&...) {
        try {
            this->Update();
            this->UI();
        }
        catch (MulNX::Exception& e) {

        }
        });

    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [this](auto&&...) {
        static MulNX::Memory::Pattern testP("F3 ?? ?? ?? ?? 8B 52 ?? E8 ?? ?? ?? ?? 48 8D ?? ?? 48 8D ?? ?? E8 ?? ?? ?? ?? 80 BE");
        auto t = this->CS2->client.GetTextRegion().FindRegion(testP).Data();

        static auto hook = MulNX::Hook::Create((uint8_t*)t, [this](MulNX::Hook* hk, RegContext* ctx) {
            auto f = ctx->xmm0.m128_f32[0];
            ctx->xmm0.m128_f32[0] = this->CS2->CSGlobalVars->curtime - 0.2;
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        hook->Attach();

        static MulNX::Memory::Pattern testP2("48 8B F0 48 85 C0 0F 84 ?? ?? ?? ?? 48 8B 0D ?? ?? ?? ?? 80 79 ?? 00 74 ?? C7 04 3B");
        auto t2 = this->CS2->client.GetTextRegion().FindRegion(testP2).Data();

        static auto hook2 = MulNX::Hook::Create((uint8_t*)t2, [this](MulNX::Hook* hk, RegContext* ctx) {
            ctx->rax = (uint64_t)this->CS2Entitys->TryGetObservingPawn();
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        hook2->Attach();

        auto tp = this->CS2->client.GetBaseAddress() + 0xE89E4C;
        static auto hookp = MulNX::Hook::Create((uint8_t*)tp, [this](MulNX::Hook* hk, RegContext* ctx) {
            ctx->rsi = (uint64_t)this->CS2Entitys->TryGetObservingPawn();
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        hookp->Attach();

        auto tp2 = this->CS2->client.GetBaseAddress() + 0xE8A890;
        static auto hookp2 = MulNX::Hook::Create((uint8_t*)tp2, [this](MulNX::Hook* hk, RegContext* ctx) {
            ctx->rax = (uint64_t)this->CS2Entitys->TryGetObservingPawn();
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        hookp2->Attach();

        auto tp3 = this->CS2->client.GetBaseAddress() + 0xE8C11B;
        static auto hookp3 = MulNX::Hook::Create((uint8_t*)tp3, [this](MulNX::Hook* hk, RegContext* ctx) {
            ctx->rax = (uint64_t)this->CS2Entitys->TryGetObservingPawn();
            return MulNX::Hook::Then::Continue;
            }, true) | value_or_throw;
        hookp3->Attach();

        
        


        // auto t = this->CS2->client.GetBaseAddress() + 0xEC0DC0;
        // static auto hook = MulNX::Hook::Create((uint8_t*)t, [this](MulNX::Hook* hk, RegContext* ctx) {
        //     const char* p = (const char*)(ctx->rdx);
        //     p += 3;
        //     auto s = MulNX::Memory::ReadString(p);
        //     return MulNX::Hook::Then::Return;
        //     }) | value_or_throw;
        // //hook->Attach();

        // auto t2 = this->CS2->client.GetBaseAddress() + 0xBE47D0;
        // static auto hook2 = MulNX::Hook::Create((uint8_t*)t2, [this](MulNX::Hook* hk, RegContext* ctx) {
        //     const char* p = (const char*)(ctx->rcx);
        //     auto s = MulNX::Memory::ReadString(p).value();
        //     this->LogInfo(std::string(s));
        //     return MulNX::Hook::Then::Continue;
        //     }) | value_or_throw;
        // hook2->Attach();

        });

    this->SubscribeSync("Hook/LoadLibraryExW/engine2.dll", [this](auto&&...) {
        auto engine2base = (uint8_t*)this->CS2->engine2.GetBaseAddress();

        // static auto hook2 = MulNX::Hook::Create(engine2base + 0x1ACA70, [this](MulNX::Hook* hk, RegContext* ctx) {
        //     const char* p = (const char*)(ctx->rdx);
        //     auto s = MulNX::Memory::ReadString(p).value();
        //     if (s.find("rain_fx") != std::string::npos) {
        //         return MulNX::Hook::Then::Return;
        //     }
        //     this->LogInfo(std::string(s));
        //     return MulNX::Hook::Then::Continue;
        //     }) | value_or_throw;
        // hook2->Attach();

        });

    this->SubscribeSync("Hook/CSMainLoop", [&](auto&&...) {
        auto clientBase = (uint8_t*)this->CS2->client.GetBaseAddress();

        // if (this->pInputSystem->IsKeyPressed('O')) {
        //     auto a1 = this->FindModule<ClientPanorama>()->FindHudElement("CCSGO_HudWinPanel") - 32;
        //     using SetVisible_t = void(__fastcall*)(__int64, __int64);
        //     auto t = clientBase + 0xECA9B0;
        //     reinterpret_cast<SetVisible_t>(t)(a1, 0);
        // }

        if (this->pInputSystem->IsKeyPressed('O')) {
            auto a1 = this->FindModule<ClientPanorama>()->FindHudElement("CCSGO_HudDeathPanel") - 32;
            using SetVisible_t = void(__fastcall*)(__int64);
            auto t = clientBase + 0xE8A860;
            reinterpret_cast<SetVisible_t>(t)(a1);
        }

        // if (this->pInputSystem->IsKeyPressed('K')) {
        //     auto a1 = this->FindModule<ClientPanorama>()->FindHudElement("CCSGO_HudChat") - 32;
        //     using f = __int64 (*)(__int64 a1, const char* a2);
        //     auto t = clientBase + 0xE7AF90;
        //     reinterpret_cast<f>(t)(a1, "test");
        // }
        // static int idx = 0;
        // auto a1 = this->FindModule<ParticleManager>();
        // if (this->pInputSystem->CheckComboClick('L', 2)) {            
        //     a1->CreateParticle(&idx,
        //         "particles/rain_fx/rain_volume_vanity.vpcf", 2, 0, 0, 0, 0);
        // }
        // if (idx == 0)return;
        // auto pawn = this->CS2Entitys->GetLocalPlayerPawnEx();
        // if (!pawn)return;
        // CS2::CGameSceneNode* node = MulNX::MRead(pawn->pGameSceneNode());
        // auto pos = MulNX::MRead(node->vecAbsOrigin());
        // a1->UpdateParticle(idx, 0, &pos, 0);
        });

    auto k1 = CS2::FindWeapon("weapon_ak47")->damageType;

    return true;
}

void CS2Test::ProcessMsg(MulNX::Message& msg) {
    switch (msg.type) {
    case "Core/Tick30min"_hash: {
        //this->AsyncCommand("playdemo 111");
        break;
    }
    }
}