#pragma once
#include <tks/Framework/Framework.hpp>
#include <Game/tree/tree.hpp>

class CSController;
class ClientEntitySystem final :public tks::Module<ClientEntitySystem> {
    CSController* CS2 = nullptr;

    bool Init()override;
public:
    CS2::C_BaseEntity* GetBaseEntity(int index);
    CS2::C_BaseEntity* GetBaseEntityFromHandle(CS2::CBaseHandle handle);
    std::optional<std::pair<CS2::CCSPlayerController*, CS2::C_CSPlayerPawn*>> TryGetPlayer(int index);

    CS2::C_CSPlayerPawn* GetLocalPlayerPawnEx();

    CS2::C_CSPlayerPawn* TryGetObservingPawn();
    std::optional<Steam64UID> TryGetObservingSteam64UID()noexcept;
    std::optional<CS2::CBaseHandle> TryGetControllerHandle(CS2::CCSPlayerController* pController);
    CS2::CCSPlayerController* FindControllerBySteam64UID(Steam64UID uid, int* pIndex = nullptr);
    std::optional<Steam64UID> GetWeaponOwnerSteamID(CS2::C_CSWeaponBase* pWeapon);
    std::optional<int> GetEntityIndex(CS2::C_BaseEntity*);
};