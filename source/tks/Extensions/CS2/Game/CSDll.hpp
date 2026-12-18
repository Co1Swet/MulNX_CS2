#pragma once
#include <tks/Framework/Config/Config.hpp>
#include <tks/Utils/WinExt/WinExt.hpp>
#include <tks/ThirdParty/cs2_dumper/offsets.hpp>
#include <Game/tree/tree.hpp>
#include "C_CSGameRules.hpp"

namespace CS2 {
    namespace Module {
        class Client :public tks::Memory::DllModule {
        public:
            using tks::Memory::DllModule::DllModule;
            uintptr_t dwEntityList() { return tks::MRead<uintptr_t>(this->GetBaseAddress() + cs2_dumper::offsets::client_dll::dwEntityList); }
            uintptr_t dwGameEntitySystem() { return tks::MRead<uintptr_t>(this->GetBaseAddress() + cs2_dumper::offsets::client_dll::dwGameEntitySystem); }
            int dwGameEntitySystem_highestEntityIndex() { return tks::MRead<int>(this->dwGameEntitySystem() + cs2_dumper::offsets::client_dll::dwGameEntitySystem_highestEntityIndex); }
            CS2::C_CSGameRules* dwGameRules() { return tks::MRead<CS2::C_CSGameRules*>(this->GetBaseAddress() + cs2_dumper::offsets::client_dll::dwGameRules); }
            float* dwViewMatrix() { return reinterpret_cast<float*>(this->GetBaseAddress() + cs2_dumper::offsets::client_dll::dwViewMatrix); }
            float* dwViewAngles() { return reinterpret_cast<float*>(this->GetBaseAddress() + cs2_dumper::offsets::client_dll::dwViewAngles); }
            CS2::CCSPlayerController* dwLocalPlayerController() { return tks::MRead(reinterpret_cast<CS2::CCSPlayerController**>(this->GetBaseAddress() + cs2_dumper::offsets::client_dll::dwLocalPlayerController)); }

            // 这个东西只在作为玩家的局内有用
            CS2::C_CSPlayerPawn* dwLocalPlayerPawn() { return tks::MRead(reinterpret_cast<CS2::C_CSPlayerPawn**>(this->GetBaseAddress() + cs2_dumper::offsets::client_dll::dwLocalPlayerPawn)); }
            //CS2::C_PlantedC4* dwPlantedC4() { return tks::MRead(reinterpret_cast<CS2::C_PlantedC4**>(this->GetBaseAddress() + cs2_dumper::offsets::client_dll::dwPlantedC4)); }

        };

        class engine2 : public tks::Memory::DllModule {
        public:
            using tks::Memory::DllModule::DllModule;

            void** ppBuildNumber() { return Schema<void*>(this, cs2_dumper::offsets::engine2_dll::dwBuildNumber); }
            void** ppNetworkGameClient() { return Schema<void*>(this, cs2_dumper::offsets::engine2_dll::dwNetworkGameClient); }
            void** ppClientTickCount() { return Schema<void*>(this, cs2_dumper::offsets::engine2_dll::dwNetworkGameClient_clientTickCount); }
            void** ppDeltaTick() { return Schema<void*>(this, cs2_dumper::offsets::engine2_dll::dwNetworkGameClient_deltaTick); }
            //void** ppIsBackgroundMap() { return Schema<void*>(this, cs2_dumper::offsets::engine2_dll::dwNetworkGameClient_isBackgroundMap); }
            void** ppLocalPlayer() { return Schema<void*>(this, cs2_dumper::offsets::engine2_dll::dwNetworkGameClient_localPlayer); }
            void** ppMaxClients() { return Schema<void*>(this, cs2_dumper::offsets::engine2_dll::dwNetworkGameClient_maxClients); }
            void** ppServerTickCount() { return Schema<void*>(this, cs2_dumper::offsets::engine2_dll::dwNetworkGameClient_serverTickCount); }
            void** ppSignOnState() { return Schema<void*>(this, cs2_dumper::offsets::engine2_dll::dwNetworkGameClient_signOnState); }
            void** ppWindowHeight() { return Schema<void*>(this, cs2_dumper::offsets::engine2_dll::dwWindowHeight); }
            void** ppWindowWidth() { return Schema<void*>(this, cs2_dumper::offsets::engine2_dll::dwWindowWidth); }
        };
    }
}