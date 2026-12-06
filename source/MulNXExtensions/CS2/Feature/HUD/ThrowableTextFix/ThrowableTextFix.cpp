#include "ThrowableTextFix.hpp"
#include <Mirror/CS2Hash/CS2Hash.hpp>
#include <Game/StaticWeapons/StaticWeapons.hpp>

// ===== 1. 就地结构：按七条原生 CCSUsrMsg_RadioText 的 client wrapper dump 对齐 =====
struct RTP_ParamRep {
    uint64_t         header{};        // P+0：原生低32=4（高32 是分配器残留，不模拟）
    CS2::CUtlString* items[5]{};      // P+8 起；原生 4 个有效，第 5 个未初始化
};
struct RTP_ParamContainer {
    uint64_t      unk0{};             // +0x00 原生恒 0
    uint64_t      count{};            // +0x08 打包：低32=count(4)，高32=capacity(7)
    RTP_ParamRep* rep{};              // +0x10
};
struct RTP_Args {
    uint8_t            pad[0x48]{};   // formatter 不读 +0x00..0x47
    RTP_ParamContainer params{};      // +0x48
    uint64_t           pTemplate{};   // +0x60  ★ tagged CUtlString*，原生 tag=2
    uint32_t           unk68 = 3;     // +0x68  原生恒 3（server n3_1 = n3）
    int32_t            clientSlot{};  // +0x6C  sub_180AC5DB0 / sub_1811A76C0
    uint8_t            tail[0x20]{};
};
static_assert(sizeof(RTP_ParamContainer) == 24);
static_assert(offsetof(RTP_ParamContainer, count) == 8);
static_assert(offsetof(RTP_ParamContainer, rep) == 0x10);
static_assert(offsetof(RTP_ParamRep, items) == 8);
static_assert(offsetof(RTP_Args, params) == 0x48);
static_assert(offsetof(RTP_Args, pTemplate) == 0x60);
static_assert(offsetof(RTP_Args, clientSlot) == 0x6C);
static_assert(alignof(CS2::CUtlString) >= 4, "Pack(tag=2) 后 &~3 必须还原原指针");

struct RTP_Msg {
    RTP_Args        a{};
    RTP_ParamRep    rep{};
    CS2::CUtlString elems[5]{};
    CS2::CUtlString tmpl{};

    RTP_Msg(int32_t slot, const char* playerName,
        const char* location, const char* bodyToken, bool isAuto) {
        const bool  hasLoc = location && *location;
        const char* token = hasLoc ? "#Game_radio_location" : "#Game_radio";

        // +0x60 放本地化 token，不是成品串。20B > 15B SSO → 走堆，
        // formatter 的 if (*(v5+24) > 0xF) v5 = *(QWORD*)v5 会自动解堆指针。
        this->tmpl.Assign(token, std::strlen(token));

        for (int i = 0; i < 5; ++i) this->rep.items[i] = &this->elems[i];
        this->rep.header = 4;

        this->a.params.rep = &this->rep;
        this->a.params.count = 0x0000000700000004ull;               // dump: 30064771076
        this->a.pTemplate = CS2::CUtlString::Pack(&this->tmpl, 2);
        this->a.unk68 = 3;
        this->a.clientSlot = slot;

        auto put = [&](int i, const char* s) {
            if (!s) s = "";                    // 原生 NULL → 全局 p_p_world 空串
            this->elems[i].Assign(s, std::strlen(s));
            };

        // server: sub_180148A50(v66, "#SLOTNAME[%d]%s", slot, 名字)
        // formatter: V_StringAfterPrefix → V_atoi → sub_180AC5DB0 → sub_1809426C0
        const std::string slotName = std::format("#SLOTNAME[{}]{}", slot, playerName);
        put(0, slotName.c_str());                          // ★ 名字归属链
        put(1, hasLoc ? location : bodyToken);             // 地点；无地点时 token 顶到 items[1]
        put(2, hasLoc ? bodyToken : "");
        put(3, isAuto ? "auto" : "");                      // ★ 小写；非投掷留空
        // elems[4] 留空：count=4，formatter 不读
    }
    RTP_Msg(const RTP_Msg&) = delete;
    RTP_Msg& operator=(const RTP_Msg&) = delete;
};

void ThrowableTextFix::Menu() {
    MulNX::UI::Checkbox("投掷物文字提示", this->enable);
}
bool ThrowableTextFix::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [this](auto&&...) {
        this->pEmitRadioMsgParams = (EmitRadioMsgParams_t)this->CS2->client.GetTextRegion()
            .FindRegion(CS2::Signatures::Hud::Chat::Func_EmitRadioMsgParams).Data();
        });

    this->SubscribeSync("Hook/FireEventClientSide/weapon_fire/Pre", [this](MulNX::Message& msg) {
        auto&& [pEvent] = msg.Access<CS2::CGameEvent*>();
        return this->OnWeaponFire(pEvent);
        });

    this->UIRegisterCallback("UI.HUDChat", [this](auto&&...) {
        this->Menu();
        });

    return true;
}
void ThrowableTextFix::OnWeaponFire(CS2::CGameEvent* pEvent) {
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
    auto name = pThrower->GetPlayerName();
    auto pThrowerPawn = pEvent->GetPlayerPawn(userid);
    if (!pThrowerPawn)return;

    auto* pStaticWeapon = CS2::FindWeapon(pWeaponName);
    if (!pStaticWeapon)return;
    if (pStaticWeapon->grenade == CS2::GrenadeKind::None)return;

    const char* type = nullptr;
    switch (pStaticWeapon->grenade) {
    case CS2::GrenadeKind::Molotov:type = "#SFUI_TitlesTXT_Molotov_in_the_hole";break;
    case CS2::GrenadeKind::Incendiary:type = "#SFUI_TitlesTXT_Incendiary_in_the_hole";break;
    case CS2::GrenadeKind::Smoke:type = "#SFUI_TitlesTXT_Smoke_in_the_hole";break;
    case CS2::GrenadeKind::Flash:type = "#SFUI_TitlesTXT_Flashbang_in_the_hole";break;
    case CS2::GrenadeKind::HE:type = "#SFUI_TitlesTXT_Fire_in_the_hole";break;
    case CS2::GrenadeKind::Decoy:type = "#SFUI_TitlesTXT_Decoy_in_the_hole";break;
    }

    if (!type)return;
    const char* place = *pThrowerPawn->m_szLastPlaceName();
    auto o = this->CS2Entitys->GetEntityIndex(pThrower);
    if (!o)return;
    auto slot = *o - 1;

    RTP_Msg msg{ slot,name,place,type,true };    
    this->pEmitRadioMsgParams(nullptr, &msg);
}