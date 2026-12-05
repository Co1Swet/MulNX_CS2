#include "ThrowableVoiceFix.hpp"
#include <Feature/Sound/HitSoundFix/HitSoundFix.hpp>
#include <Game/tree/Econ.hpp>

bool ThrowableVoiceFix::Init() {

    static MulNX::Memory::DllModule server{};
    static MulNX::Memory::DllModule scenefilecache{};

    this->SubscribeSync("Hook/LoadLibraryExW/scenefilecache.dll", [&](auto&&...) {
        scenefilecache = MulNX::Memory::DllModule(L"scenefilecache.dll");
        });

    this->SubscribeSync("Hook/LoadLibraryExW/server.dll", [&](auto&&...) {
        server = MulNX::Memory::DllModule(L"server.dll");
        CS2::CResponseCriteriaSet::pCtor = (CS2::CResponseCriteriaSet::Ctor_t)server.GetTextRegion()
            .FindRegion(CS2::Signatures::Econ::CResponseCriteriaSet::Ctor).Data();
        CS2::CResponseCriteriaSet::pDtor = (CS2::CResponseCriteriaSet::Dtor_t)server.GetTextRegion()
            .FindRegion(CS2::Signatures::Econ::CResponseCriteriaSet::Dtor).Data();
        CS2::CResponseCriteriaSet::pSetStr = (CS2::CResponseCriteriaSet::SetStr_t)server.GetTextRegion()
            .FindRegion(CS2::Signatures::Econ::CResponseCriteriaSet::SetStr).Data();
        });

    this->SubscribeSync("Hook/CSMainLoop", [&](auto&&...) {
        auto clientBase = (uint8_t*)this->CS2->client.GetBaseAddress();

        if (this->pInputSystem->CheckComboClick('O', 2)) {
            auto* srv = (uint8_t*)server.GetBaseAddress();
            auto* sfc = (uint8_t*)scenefilecache.GetBaseAddress();
            auto* cli = (uint8_t*)this->CS2->client.GetBaseAddress();

            using Fn_Get = uintptr_t(__fastcall*)(void*);                                      // vtable[+16]
            using Fn_Query = bool(__fastcall*)(void*, void*, void*, void*);                 // vtable[+8]
            using Fn_Manager = uintptr_t(__fastcall*)();                                           // sub_180839930
            using Fn_ByDef = CS2::C_EconItemView*(__fastcall*)(void*, uint16_t, int, uint8_t);              // sub_1811381E0

            // ---- 1. client 静态根：off_18221E3C8 ----------------------------------
            //   sub_1800B80B0 注册桩写死 qword_182531CC0 = &off_18221E3C8
            //   sub_18096D860 里 (*off_18221E3C8)[2](off_18221E3C8) 按「直接对象指针」用
            //   兼容一层「指针的指针」形态（p_p____7... 那种），不靠猜
            const uintptr_t rootSlot = (uintptr_t)(cli + 0x221E3C8);
            uintptr_t pMgr = *(uintptr_t*)rootSlot;

            // ---- 2. 唯一一次 getter：pMgr vtable[+16] -> CResponseSystem* ---------
            uintptr_t pResp = 0;
            auto g = *(Fn_Get*)(*(uintptr_t*)pMgr + 16);   // 与 sub_18096D860 的 (*off)[2] 同一步
            pResp = g((void*)pMgr);

            uintptr_t vtResp = MulNX::MRead((uintptr_t*)pResp);
            
            auto* pOBingPawn = this->CS2Entitys->TryGetObservingPawn();
            if (!pOBingPawn)return;

            auto* pCtrl = this->CS2Entitys->GetBaseEntityFromHandle(pOBingPawn->m_hController()->value)
                ->As<CS2::CCSPlayerController>();
            if (!pCtrl)return;

            const uint16_t defIdx = MulNX::MRead(pCtrl->m_nPawnCharacterDefIndex());
            this->LogInfo(std::format("[RR] defIdx(+0x942)={}", defIdx));
            if (!defIdx)return;

            uintptr_t mgr = ((Fn_Manager)(cli + 0x839930))();                        // sub_180839930
            auto view = ((Fn_ByDef)(cli + 0x11381E0))((void*)mgr, defIdx, 0, 0); // sub_1811381E0
            if (MulNX::MRead(view->m_iItemDefinitionIndex()) != defIdx)return;

            auto pDef = view->GetEconItemDefinition();
            auto pKV = pDef->GetKV();

            std::string model;
            auto res = pKV->FindKey("vo_prefix");
            if (res) {
                model = res->Internal_GetString();
            }
            if (model.empty()) {
                res = pKV->FindKey("model_player");
                if (!res)return;
                model = res->Internal_GetString();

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
                    return s;
                    };
                model = normalizeModel(model);
            }
            if (model.empty())return this->LogError("无法补充语音信息");

            // ---- 4. criteria(server.dll) + 主动查询(sfc) --------------------------
            const char* concept_ = "Radio.Molotov";
            CS2::CResponseCriteriaSet set{};
            set.SetStr("concept", concept_, 5.0f, 0);
            set.SetStr("model", model.c_str(), 1.0f, 0);

            auto fnQuery = *(Fn_Query*)(vtResp + 8);
            alignas(16) uint8_t out[512]{};
            const bool ok = fnQuery((void*)pResp, &set, out, nullptr);   // R9 = nullptr

            this->FindModule<HitSoundFix>()->EmitHurtFeedbackSound(pOBingPawn, nullptr, (const char*)(out + 1));
        }
        });

    return true;
}