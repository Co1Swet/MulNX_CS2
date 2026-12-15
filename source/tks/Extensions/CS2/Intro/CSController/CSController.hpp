#pragma once
#include <tks/Framework/Framework.hpp>
#include <tks/Utils/WinExt/WinExt.hpp>
#include <Intro/Signatures.hpp>
#include <Game/Games.hpp>
#include <tks/Utils/MemInsights/RetEditor/RetEditor.hpp>
#include <tks/Utils/WinExt/HookMixin.hpp>

class CSController final :public tks::Module<CSController>, public HookMixin<CSController> {
    std::unique_ptr<tks::Hook>hkSource2Client002_Init = nullptr;
    std::unique_ptr<tks::Hook>hkSource2EngineToClient001_IsPlayingDemo = nullptr;

    RetEditor checkSource2EngineToClient001_IsPlayingDemo{};
    std::atomic<bool> Source2EngineToClient001ForceReturn = false;
    std::atomic<bool> Source2EngineToClient001ForceReturnValue = true;

    void Window();

    void OnClientLoad(tks::Message& msg);
    void OnEngine2Load(tks::Message& msg);
    void OnTier0Load(tks::Message& msg);
    void OnPanoramaLoad(tks::Message& msg);

    bool Init()override;
public:
    CS2::Module::Client client{};
    CS2::Module::engine2 engine2{};

    tks::Memory::DllModule tier0{};
    tks::Memory::DllModule panorama{};
    tks::Memory::DllModule scenesystem{};

    void* pSource2Client002 = nullptr;
    void* Source2EngineToClient001 = nullptr;
    
    // CS2全局变量
    CCSGlobalVars* CSGlobalVars{};
    std::atomic<Steam64UID> localSteamUID{};
};