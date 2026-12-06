#include "HookGameEvents.hpp"

// typedef CS2::CGameEvent* (*CGameEventManager_CreateEvent_t)(void* This, const char* name, bool bForce /*= false*/, int* pCookie /*= NULL*/); //:006
// typedef bool (*CGameEventManager_FireEvent_t)(void* This, CS2::CGameEvent* event, bool bDontBroadcast /*= false*/); //:007
// typedef bool (*CGameEventManager_FireEventClientSide_t)(void* This, CS2::CGameEvent* event); //:008
// typedef void (*CGameEventManager_FreeEvent_t)(void* This, CS2::CGameEvent* event); //:010

enum class CS2GameEventID :int {
    player_hurt = 16,
    player_death = 53,
    player_footstep = 54,
    weapon_fire = 160,
    player_blind = 203
};

consteval uint64_t ParseGameEventPre(const CS2GameEventID& event) {
    switch (event) {
    case CS2GameEventID::player_hurt:return "Hook/FireEventClientSide/player_hurt/Pre"_hash;
    case CS2GameEventID::player_death:return "Hook/FireEventClientSide/player_death/Pre"_hash;
    case CS2GameEventID::player_footstep:return "Hook/FireEventClientSide/player_footstep/Pre"_hash;
    case CS2GameEventID::weapon_fire:return "Hook/FireEventClientSide/weapon_fire/Pre"_hash;
    case CS2GameEventID::player_blind:return "Hook/FireEventClientSide/player_blind/Pre"_hash;
    }
}
consteval uint64_t ParseGameEventPost(const CS2GameEventID& event) {
    switch (event) {
    case CS2GameEventID::player_hurt:return "Hook/FireEventClientSide/player_hurt/Post"_hash;
    case CS2GameEventID::player_death:return "Hook/FireEventClientSide/player_death/Post"_hash;
    case CS2GameEventID::player_footstep:return "Hook/FireEventClientSide/player_footstep/Post"_hash;
    case CS2GameEventID::weapon_fire:return "Hook/FireEventClientSide/weapon_fire/Post"_hash;
    case CS2GameEventID::player_blind:return "Hook/FireEventClientSide/player_blind/Post"_hash;
    }
}

bool HookGameEvents::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [this](MulNX::Message& msg) {
        auto t = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::GameEvent::Pos_FireEventsClientSide_AcquiredLock).Data();
        this->hkPos_FireEventsClientSide_AcquiredLock = MulNX::Hook::Create(t, [this](MulNX::Hook* hk, RegContext* ctx) {
            auto event = reinterpret_cast<CS2::CGameEvent*>(ctx->rsi);            
            return this->OnPre(event);
            }, true) | value_or_throw;
        this->RegisterAttachHook(this->hkPos_FireEventsClientSide_AcquiredLock, "Pos_FireEventsClientSide_AcquiredLock where rsi is *event");

        auto t2 = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::GameEvent::Pos_FireEventsClientSide_BeforeNormalRelease).Data();
        this->hkPos_FireEventsClientSide_BeforeNormalRelease = MulNX::Hook::Create(t2, [this](MulNX::Hook* hk, RegContext* ctx) {
            auto event = reinterpret_cast<CS2::CGameEvent*>(ctx->rsi);
            return this->OnPost(event);
            }, true) | value_or_throw;
        this->RegisterAttachHook(this->hkPos_FireEventsClientSide_BeforeNormalRelease, "Pos_FireEventsClientSide_BeforeNormalRelease where rsi is *event");
        });

    return true;
}
MulNX::Hook::Then HookGameEvents::OnPre(CS2::CGameEvent* event) {
#ifdef _DEBUG
    auto name = event->GetEventName();
    if (std::string_view(name) == "grenade_thrown") {
        int x = 0;
        ++x;
    }
#endif
    auto id = event->GetID();
    uint64_t hash;
    switch (static_cast<CS2GameEventID>(id)) {
    case CS2GameEventID::player_hurt:hash = ParseGameEventPre(CS2GameEventID::player_hurt);break;
    case CS2GameEventID::player_death:hash = ParseGameEventPre(CS2GameEventID::player_death);break;
    case CS2GameEventID::weapon_fire:hash = ParseGameEventPre(CS2GameEventID::weapon_fire);break;
    default: return MulNX::Hook::Then::Continue;
    }
    MulNX::Message msg(hash);
    auto&& [pEvent] = msg.Access<CS2::CGameEvent*>();
    pEvent = event;
    this->PublishSync(msg);

    return MulNX::Hook::Then::Continue;
}
MulNX::Hook::Then HookGameEvents::OnPost(CS2::CGameEvent* event) {
    auto id = event->GetID();
    uint64_t hash;
    switch (static_cast<CS2GameEventID>(id)) {
    case CS2GameEventID::player_hurt:hash = ParseGameEventPost(CS2GameEventID::player_hurt);break;
    case CS2GameEventID::player_death:hash = ParseGameEventPost(CS2GameEventID::player_death);break;
    default: return MulNX::Hook::Then::Continue;
    }
    MulNX::Message msg(hash);
    auto&& [pEvent] = msg.Access<CS2::CGameEvent*>();
    pEvent = event;
    this->PublishSync(msg);
    return MulNX::Hook::Then::Continue;
}