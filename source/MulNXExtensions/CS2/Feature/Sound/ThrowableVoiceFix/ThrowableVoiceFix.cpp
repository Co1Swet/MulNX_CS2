#include "ThrowableVoiceFix.hpp"
#include <Game/tree/Econ.hpp>
#include <Game/StaticWeapons/StaticWeapons.hpp>
#include <Mirror/CS2Hash/CS2Hash.hpp>

void ThrowableVoiceFix::Menu() {
    MulNX::UI::Checkbox("投掷物声音修复", this->enable);
}

bool ThrowableVoiceFix::Init() {
    this->pCSInventoryManager = this->FindModule<CSInventoryManager>();
    this->pResponseSystemMgr = this->FindModule<ResponseSystemMgr>();
    
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [this](auto&&...) {
        this->pPlayEntitySound = this->FindModule<HitSoundFix>()->pPlayEntitySound;
        });

    this->SubscribeSync("Hook/FireEventClientSide/weapon_fire/Pre", [this](MulNX::Message& msg) {
        auto&& [pEvent] = msg.Access<CS2::CGameEvent*>();
        return this->OnWeaponFire(pEvent);
        });

    this->UIRegisterCallback("UI.Sound", [this](auto&&...) {
        return this->Menu();
        });

    return true;
}
void ThrowableVoiceFix::OnWeaponFire(CS2::CGameEvent* pEvent) {
    if (this->enable.load() == false)return;
    static CS2::CKV3MemberName userid{ this->CS2Hashs->userid, -1, nullptr };
    static CS2::CKV3MemberName weapon{ this->CS2Hashs->weapon, -1, nullptr };

    auto pWeaponName = pEvent->GetString(weapon);
    if (!pWeaponName || pWeaponName[0] == '\0') {
        this->LogWarning("无武器的weapon_fire事件，已丢弃");
        return;
    }
    auto pThrower = pEvent->GetPlayerController(userid);
    if (!pThrower)return;
    auto pOBing = this->CS2Entitys->TryGetObservingPawn();
    if (pOBing && MulNX::MRead(pOBing->m_iTeamNum()) != MulNX::MRead(pThrower->m_iTeamNum()))return;
    auto pThrowerPawn = pEvent->GetPlayerPawn(userid);
    if (!pThrowerPawn)return;

    auto* pStaticWeapon = CS2::FindWeapon(pWeaponName);
    if (!pStaticWeapon)return;
    if (pStaticWeapon->grenade == CS2::GrenadeKind::None)return;

    const char* queryConcept = nullptr;
    switch (pStaticWeapon->grenade) {
    case CS2::GrenadeKind::Molotov:queryConcept = "Radio.Molotov";break;
    case CS2::GrenadeKind::Incendiary:queryConcept = "Radio.Incendiary";break;
    case CS2::GrenadeKind::Smoke:queryConcept = "Radio.Smoke";break;
    case CS2::GrenadeKind::Flash:queryConcept = "Radio.Flashbang";break;
    case CS2::GrenadeKind::HE:queryConcept = "Radio.FireInTheHole";break;
    case CS2::GrenadeKind::Decoy:queryConcept = "Radio.Decoy";break;
    }
    if (!queryConcept)return;

    const uint16_t defIdx = MulNX::MRead(pThrower->m_nPawnCharacterDefIndex());
    if (!defIdx)return;

    auto view = this->pCSInventoryManager->FindEconItemViewByDefinitionIndex(defIdx);
    if (MulNX::MRead(view->m_iItemDefinitionIndex()) != defIdx)return;
    auto pKV = view->GetEconItemDefinition()->GetKV();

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

    CS2::CResponseCriteriaSet set{};
    set.SetStr("concept", queryConcept, 5.0f, 0);
    set.SetStr("model", model.c_str(), 1.0f, 0);

    auto pResponseSystem = this->pResponseSystemMgr->GetResponseSystem();
    CS2::CResponseQueryResult queryResult{};
    const bool ok = pResponseSystem->Query(&set, &queryResult);

    if (!ok)return;
    this->pPlayEntitySound(pThrowerPawn, nullptr, queryResult.str1);
}