#include "CS2Test.hpp"
#include <MulNXUtils/AddressCheck.hpp>
#include <Feature/HUD/HookDamageReport/HookDamageReport.hpp>
#include <unordered_set>
#include <Game/StaticWeapons/StaticWeapons.hpp>
#include <Support/ClientPanorama/ClientPanorama.hpp>
#include <Mirror/ParticleManager/ParticleManager.hpp>
#include <Mirror/CS2Hash/CS2Hash.hpp>
#include <Support/TimeController/TimeController.hpp>
#include <Game/tree/Econ.hpp>
#include <Feature/Sound/HitSoundFix/HitSoundFix.hpp>

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdlib>

#pragma pack(push, 8)

// 80B/项：BD70 的 80LL*v9 与 dtor 的 80LL*v3 互证
struct CriteriaEntry {
    uint8_t  meta[10];      // +0..+9  ：C720/C930 管理，见下
    char     value[64];     // +10..+73：V_strncpy(v12, a3, 64)
    uint16_t unk74;         // +74..+75：未在本函数写
    float    weight;        // +76..+79：*(float*)(...+76) = a4  → 5.0f
};

struct CriteriaBitmap {
    uint32_t covered;       // +0x20 / set+32：BD70 写 v15
    uint32_t dwordCount;    // +0x24 / set+36：n2
    union                   // +0x28 / set+40：<=2 DWORD 内联，否则堆指针
    {
        uint32_t inlineBits[2];
        uint32_t* pBits;
    } bits;
};

struct CResponseCriteriaSet {
    void* vftable;             // +0x00  CResponseCriteriaSet::`vftable'
    uint16_t size;                // +0x08  dtor 循环计数 *(WORD*)(set+8)
    uint16_t allocAndFlags;       // +0x0A  &0x7FFF = 容量；bit15 = 标志
    uint32_t growSize;            // +0x0C  sub_180CEA0F0(set+8, 0, 1) 推断 = 1
    CriteriaEntry* elements;      // +0x10  80B * (allocAndFlags & 0x7FFF)

    uint16_t firstFreeSentinel;   // +0x18  = 0xFFFF（+24 低 WORD）
    uint16_t maxSlotPlusOne;      // +0x1A  = 0（+26 高 WORD，BD70 读作 int16 v15）
    int16_t  freeListHead;        // +0x1C  = -1（+28，dtor 的 free-list head）
    uint16_t pad30;               // +0x1E

    CriteriaBitmap bitmap;        // +0x20..+0x2F

    uint8_t  allowOverwrite;      // +0x30  ctor = 1；BD70 的 else-if 判据
    // 对象实际大小未知：至少 0x31，按 8 对齐大概率 0x38。
    // 不要依赖 sizeof()，分配用 0x40 或游戏 allocator。
};

#pragma pack(pop)

static_assert(sizeof(CriteriaEntry) == 80);
static_assert(offsetof(CriteriaEntry, value) == 10);
static_assert(offsetof(CriteriaEntry, weight) == 76);

static_assert(offsetof(CResponseCriteriaSet, vftable) == 0x00);
static_assert(offsetof(CResponseCriteriaSet, size) == 0x08);
static_assert(offsetof(CResponseCriteriaSet, allocAndFlags) == 0x0A);
static_assert(offsetof(CResponseCriteriaSet, growSize) == 0x0C);
static_assert(offsetof(CResponseCriteriaSet, elements) == 0x10);
static_assert(offsetof(CResponseCriteriaSet, firstFreeSentinel) == 0x18);
static_assert(offsetof(CResponseCriteriaSet, maxSlotPlusOne) == 0x1A);
static_assert(offsetof(CResponseCriteriaSet, freeListHead) == 0x1C);
static_assert(offsetof(CResponseCriteriaSet, bitmap) == 0x20);
static_assert(offsetof(CResponseCriteriaSet, allowOverwrite) == 0x30);
static_assert(sizeof(CriteriaBitmap) == 16);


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

    //this->AsyncCommand("playdemo 111");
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
        auto t = this->CS2->client.GetBaseAddress() + 0xEC0DC0;
        static auto hook = MulNX::Hook::Create((uint8_t*)t, [this](MulNX::Hook* hk, RegContext* ctx) {
            const char* p = (const char*)(ctx->rdx);
            p += 3;
            auto s = MulNX::Memory::ReadString(p);
            return MulNX::Hook::Then::Return;
            }) | value_or_throw;
        //hook->Attach();

        auto tr = this->CS2->client.GetBaseAddress() + 0x11AA290;
        static auto hookr = MulNX::Hook::Create((uint8_t*)tr, [this](MulNX::Hook* hk, RegContext* ctx) {

            return MulNX::Hook::Then::Return;
            }) | value_or_throw;
        hookr->Attach();

        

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

    static MulNX::Memory::DllModule server{};
    static MulNX::Memory::DllModule scenefilecache{};

    this->SubscribeSync("Hook/LoadLibraryExW/scenefilecache.dll", [&](auto&&...) {
        scenefilecache = MulNX::Memory::DllModule(L"scenefilecache.dll");
        });
    
    this->SubscribeSync("Hook/LoadLibraryExW/server.dll", [&](auto&&...) {
        server = MulNX::Memory::DllModule(L"server.dll");
        });
    
    this->SubscribeSync("Hook/CSMainLoop", [&](auto&&...) {
        auto clientBase = (uint8_t*)this->CS2->client.GetBaseAddress();

        // ============================================================================
// RR 迁移 · 最终版（demo 可用）：client off_18221E3C8 静态根
//
// 本轮 T3（用户反编译）：
//   client sub_1800B80B0 : qword_182531CC0 = &off_18221E3C8  (工厂注册桩写死)
//   client sub_18096D860 : (*off_18221E3C8)[2](off_18221E3C8)
//                          -> RTTI -> sub_181982490(result,"default")
//                          与 server sub_180B7A720 逐位同构
//   client sub_180918570 : qword_182717B38->vt[+96](name) -> CGameResponseSystem*
//                          （字典填充器，有副作用，本版不 call，仅登记）
//   client qword_182717B38 = a2("ResponseRulesCache001") = sfc+0x11D350 单例
//
// 四次日志 T2：
//   cli/sfc/srv 基址 live→demo 全不变；server.dll 三个 criteria 函数在；
//   sfc+0x7C280 在；live 与 demo 里 client 对象 vptr 一直有效
//   demo 仅 off_181E07AE0 = 0（server 槽断，本版不再用它）
//
// 链：
//   cli+0x221E3C8 -> vtable[+16] -> pResp
//     -> 校验 pResp->vt[+8] == sfc+0x7C280
//     -> server.dll criteria(concept+model) + client.dll model 链
//     -> 主动 call -> out+1 = <family>.<stem>
//
// 零 hook、零遍历 rule 表、零 dev 命令、零缓存、零候选、零扫描。
// concept_ 唯一外部参数；函数一律 sub_XXXXXXXX 全名。
// 依赖头：<string> <format> <cstring>
// ============================================================================
        if (this->pInputSystem->CheckComboClick('O', 2)) {
            // ---- 0. 模块基址 -------------------------------------------------------
            auto* srv = (uint8_t*)server.GetBaseAddress();
            auto* sfc = (uint8_t*)scenefilecache.GetBaseAddress();
            auto* cli = (uint8_t*)this->CS2->client.GetBaseAddress();

            using Fn_Ctor = uintptr_t(__fastcall*)(void*);                                      // sub_18164B900 / sub_1801D1330
            using Fn_SetStr = int64_t(__fastcall*)(void*, const char*, const char*, float, int); // sub_18164BA80
            using Fn_Get = uintptr_t(__fastcall*)(void*);                                      // vtable[+16]
            using Fn_Query = bool(__fastcall*)(void*, void*, void*, void*);                 // vtable[+8]
            using Fn_Manager = uintptr_t(__fastcall*)();                                           // sub_180839930
            using Fn_ByDef = uintptr_t(__fastcall*)(void*, uint16_t, int, uint8_t);              // sub_1811381E0
            using Fn_GetDef = uintptr_t(__fastcall*)(void*);                                      // C_EconItemView vt[+0x80]

            auto ctorSet = (Fn_Ctor)(srv + 0x164B900);
            auto dtorSet = (Fn_Ctor)(srv + 0x1D1330);
            auto setStr = (Fn_SetStr)(srv + 0x164BA80);

            auto inModule = [](uintptr_t p, const uint8_t* b, size_t span) -> bool {
                return b && p > (uintptr_t)b && p < (uintptr_t)b + span;
                };
            auto cstr = [](const uint8_t* p, size_t cap) -> std::string {
                size_t n = 0; while (n < cap && p[n]) ++n;
                return std::string((const char*)p, n);
                };
            auto readAscii = [](uintptr_t p, size_t cap) -> std::string {
                if (p < 0x10000) return {};
                std::string s;
                try {
                    for (size_t i = 0; i < cap; ++i) {
                        char c = MulNX::MRead((const char*)(p + i));
                        if (!c) break;
                        const unsigned char u = (unsigned char)c;
                        if (u < 0x20 || u > 0x7e) return {};
                        s.push_back(c);
                    }
                }
                catch (...) { return {}; }
                return s;
                };
            auto normalizeModel = [](std::string s) -> std::string {
                const size_t slash = s.find_last_of("/\\");
                if (slash != std::string::npos) s = s.substr(slash + 1);
                const size_t dot = s.find_last_of('.');
                if (dot != std::string::npos) s = s.substr(0, dot);
                for (size_t i = 0; i + 4 <= s.size(); ++i) {
                    const char b = s[i + 1], c = s[i + 2], d = s[i + 3];
                    if (s[i] == '_' && (b == 'v' || b == 'V') && (c == 'a' || c == 'A') && (d == 'r' || d == 'R')) {
                        s = s.substr(0, i); break;
                    }
                }
                return s;   // ★ 不做 ctm_fbi -> ctm_swat（M1 实锤独立映射 fbihrt）
                };

            const uintptr_t exactQuery = (uintptr_t)(sfc + 0x7C280);

            // ---- 1. client 静态根：off_18221E3C8 ----------------------------------
            //   sub_1800B80B0 注册桩写死 qword_182531CC0 = &off_18221E3C8
            //   sub_18096D860 里 (*off_18221E3C8)[2](off_18221E3C8) 按「直接对象指针」用
            //   兼容一层「指针的指针」形态（p_p____7... 那种），不靠猜
            const uintptr_t rootSlot = (uintptr_t)(cli + 0x221E3C8);
            uintptr_t pMgr = *(uintptr_t*)rootSlot;
            auto probeMgr = [&](uintptr_t o) -> bool {
                if (!o || o < 0x10000) return false;
                try {
                    uintptr_t vt = MulNX::MRead((uintptr_t*)o);
                    return inModule(vt, cli, 0x4000000ull)
                        && inModule(MulNX::MRead((uintptr_t*)(vt + 16)), cli, 0x4000000ull);
                }
                catch (...) { return false; }
                };
            int mgrForm = 0;
            if (probeMgr(pMgr)) {
                mgrForm = 1;                                   // 直接对象指针
            }
            else if (pMgr) {
                try {
                    uintptr_t o = MulNX::MRead((uintptr_t*)pMgr);
                    if (probeMgr(o)) { pMgr = o; mgrForm = 2; } // 指针的指针
                }
                catch (...) {}
            }
            if (!mgrForm) {
                this->LogInfo(std::format(
                    "[RR] off_18221E3C8(rootSlot={:#x}) 读到 {:#x}，未解析出有效 client 对象；"
                    "build 不匹配或工厂未注册",
                    rootSlot, *(uintptr_t*)rootSlot));
                return;
            }
            this->LogInfo(std::format("[RR] rootSlot=cli+0x221E3C8={:#x}  pMgr={:#x} (形态 {})",
                rootSlot, pMgr, mgrForm));

            // ---- 2. 唯一一次 getter：pMgr vtable[+16] -> CResponseSystem* ---------
            uintptr_t pResp = 0;
            try {
                auto g = *(Fn_Get*)(*(uintptr_t*)pMgr + 16);   // 与 sub_18096D860 的 (*off)[2] 同一步
                pResp = g((void*)pMgr);
            }
            catch (...) {
                this->LogInfo(std::string("[RR] vtable[+16] 调用异常"));
                return;
            }
            this->LogInfo(std::format("[RR] vtable[+16] -> pResp={:#x}", pResp));
            if (pResp <= 0x10000) {
                this->LogInfo(std::string(
                    "[RR] getter 返回空 → client Mgr 的 default 字典在 demo 里为空；"
                    "兜底：qword_182717B38(sfc 单例)->vt[+96](\"default\") 现场取字典对象"
                    "（sub_180918570 路径，有 Insert 副作用，下一刀再开）"));
                return;
            }

            uintptr_t vtResp = 0, slot1 = 0;
            try {
                vtResp = MulNX::MRead((uintptr_t*)pResp);
                slot1 = MulNX::MRead((uintptr_t*)(vtResp + 8));
            }
            catch (...) {}
            this->LogInfo(std::format(
                "[RR] pResp.vtable={:#x} ({})  vt[+8]={:#x}  == sfc+0x7C280: {}",
                vtResp, inModule(vtResp, sfc, 0x4000000ull) ? "scenefilecache" : "?",
                slot1, (slot1 == exactQuery)));
            if (slot1 != exactQuery) {
                this->LogInfo(std::string("[RR] 不是 QUERY-READY 对象，停止（不尝试其它候选）"));
                return;
            }

            // ---- 3. model：client.dll 全动态链 ------------------------------------
            std::string model;
            const char* modelSource = "none";
            auto* pOBingPawn = this->CS2Entitys->TryGetObservingPawn();
            if (pOBingPawn) {
                try {
                    auto* e = this->CS2Entitys->GetBaseEntityFromHandle(pOBingPawn->m_hController()->value);
                    auto* pCtrl = e ? e->As<CS2::CCSPlayerController>() : nullptr;
                    if (pCtrl) {
                        const uint16_t defIdx = MulNX::MRead((uint16_t*)((uint8_t*)pCtrl + 0x942));
                        this->LogInfo(std::format("[RR] defIdx(+0x942)={}", defIdx));
                        if (defIdx) {
                            uintptr_t mgr = ((Fn_Manager)(cli + 0x839930))();                        // sub_180839930
                            uintptr_t view = ((Fn_ByDef)(cli + 0x11381E0))((void*)mgr, defIdx, 0, 0); // sub_1811381E0
                            if (view > 0x10000 && MulNX::MRead((uint16_t*)(view + 0x1BA)) == defIdx) {
                                auto g = *(Fn_GetDef*)(*(uintptr_t*)view + 0x80);
                                uintptr_t def = g((void*)view);
                                if (def > 0x10000 && MulNX::MRead((uint16_t*)(def + 0x10)) == defIdx) {
                                    for (size_t off : { (size_t)0x3A8, (size_t)0x348 }) {
                                        uintptr_t p = MulNX::MRead((uintptr_t*)(def + off));
                                        std::string raw = readAscii(p, 260);
                                        if (raw.empty()) continue;
                                        const std::string norm = normalizeModel(raw);
                                        if (!norm.empty()) {
                                            model = norm;
                                            modelSource = (off == 0x3A8) ? "vo_prefix" : "model_player";
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                catch (...) {
                    this->LogInfo(std::string("[RR] client model 链异常（已吞）"));
                }
            }
            else {
                this->LogInfo(std::string("[RR] 无 observing pawn"));
            }
            if (model.empty()) {
                this->LogInfo(std::string("[RR] model 不可用，跳过 query（root 已验活）"));
                return;
            }
            this->LogInfo(std::format("[RR] model='{}' source={}", model, modelSource));

            // ---- 4. criteria(server.dll) + 主动查询(sfc) --------------------------
            const char* concept_ = "Radio.Molotov";
            CResponseCriteriaSet set{};
            ctorSet(&set);                                       // sub_18164B900
            setStr(&set, "concept", concept_, 5.0f, 0);       // sub_18164BA80
            setStr(&set, "model", model.c_str(), 1.0f, 0);

            auto fnQuery = *(Fn_Query*)(vtResp + 8);
            alignas(16) uint8_t out[512]{};
            const bool ok = fnQuery((void*)pResp, &set, out, nullptr);   // R9 = nullptr
            dtorSet((uint8_t*)&set + 8);                         // sub_1801D1330

            this->LogInfo(std::format(
                "[RR][query] ok={} out[0]={:#x}\n"
                "      out+1   = '{}'\n"
                "      out+193 = '{}'",
                ok, out[0], cstr(out + 1, 191), cstr(out + 193, 191)));

            this->FindModule<HitSoundFix>()->EmitHurtFeedbackSound(pOBingPawn, nullptr, cstr(out + 1, 191).c_str());

            int x = 0;
            ++x;   // 断点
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
        // if (!pawn)return;0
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