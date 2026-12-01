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
    auto observerService = MulNX::MRead(pLocalPawn->m_pObserverServices());
    auto pMode = observerService->m_iObserverMode();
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

        if (this->pInputSystem->CheckComboClick('O', 2)) {
            auto t = clientBase + 0x84AA02;
            auto m = MulNX::Memory::Region((uintptr_t)t, 7);
            auto p = m.TryGetLeaTarget();

              

            float start[3]{};
            start[0] = -1252.341797f;
            start[1] = -818.236572f;
            start[2] = 199.30624f;

              

            float end[3]{};
            end[0] = 124.861511f;
            end[1] = 2457.942871f;
            end[2] = -35.54953f;

            struct float3 { float x, y, z; };            // 12B，stride 12

            struct CUtlVectorFloat3 {
                int          size = 0;         // +0x00
                float3* elements = nullptr;   // +0x08（+0x04 是隐式 padding）
                unsigned int max_capacity = 0;         // +0x10
                int          flags = 0;         // +0x14  0=几何增长；高两位=外部buffer
            };

            struct CamPath {
                CUtlVectorFloat3 vec;                  // +0x00..+0x17  (24B)
                std::uint64_t    derived[2]{};         // +0x18..+0x27  (16B，构造时清零)
                float            cachedLength = -1.0f; // +0x28
            };                                         // sizeof 对齐到 0x30，字段有效到 0x2C

            static_assert(sizeof(CUtlVectorFloat3) == 0x18);

            CamPath path{};

            auto pf = clientBase + 0x85C010;
            using get = bool(*)(uint8_t* net, float* start, float* end, CamPath* pVec);
            auto r = reinterpret_cast<get>(pf)(p, start, end, &path);

            std::vector<float3> buffer{};
            for (size_t i = 0;i < path.vec.size;++i) {
                buffer.push_back(path.vec.elements[i]);
            }

            int x = 0;
            ++x;
            return;
        }

        // if (this->pInputSystem->IsKeyPressed('O')) {
        //     auto a1 = this->FindModule<ClientPanorama>()->FindHudElement("CCSGO_HudWinPanel") - 32;
        //     using SetVisible_t = void(__fastcall*)(__int64, __int64);
        //     auto t = clientBase + 0xECA9B0;
        //     reinterpret_cast<SetVisible_t>(t)(a1, 0);
        // }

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