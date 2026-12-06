#include "ThrowableVoiceFix.hpp"
#include <Feature/Sound/HitSoundFix/HitSoundFix.hpp>
#include <Game/tree/Econ.hpp>

bool ThrowableVoiceFix::Init() {
    this->pCSInventoryManager = this->FindModule<CSInventoryManager>();
    this->pResponseSystemMgr = this->FindModule<ResponseSystemMgr>();

    this->SubscribeSync("Hook/CSMainLoop", [&](auto&&...) {
        auto clientBase = (uint8_t*)this->CS2->client.GetBaseAddress();

        if (this->pInputSystem->CheckComboClick('O', 2)) {
            auto* cli = (uint8_t*)this->CS2->client.GetBaseAddress();
            
            auto* pOBingPawn = this->CS2Entitys->TryGetObservingPawn();
            if (!pOBingPawn)return;

            auto* pCtrl = this->CS2Entitys->GetBaseEntityFromHandle(pOBingPawn->m_hController()->value)
                ->As<CS2::CCSPlayerController>();
            if (!pCtrl)return;

            const uint16_t defIdx = MulNX::MRead(pCtrl->m_nPawnCharacterDefIndex());
            if (!defIdx)return;

            auto view = this->pCSInventoryManager->FindEconItemViewByDefinitionIndex(defIdx); // sub_1811381E0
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

            const char* concept_ = "Radio.Molotov";
            CS2::CResponseCriteriaSet set{};
            set.SetStr("concept", concept_, 5.0f, 0);
            set.SetStr("model", model.c_str(), 1.0f, 0); 
            
            alignas(16) uint8_t out[512]{};
            auto pResponseSystem = this->pResponseSystemMgr->GetResponseSystem();
            const bool ok = pResponseSystem->Query(&set, out, nullptr);   // R9 = nullptr

            this->FindModule<HitSoundFix>()->EmitHurtFeedbackSound(pOBingPawn, nullptr, (const char*)(out + 1));
        }
        });

    return true;
}