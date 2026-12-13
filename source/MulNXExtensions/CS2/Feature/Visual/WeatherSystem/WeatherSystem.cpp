#include "WeatherSystem.hpp"
#include <Mirror/ResourceSystem/ResourceSystem.hpp>

auto path = "particles/general/newrain.vpcf";

bool WeatherSystem::Init() {
    (*this)
        .SubscribeAsync("Game/NewRound")
        ;

    this->SubscribeSync("Hook/FrameStage/NetworkAnimationUpdate/Post", [](auto&&...) {
        try {
            ins->Update();
            ins->OnStage();
        }
        catch (const MulNX::Exception& e) {
            ins->LogError(e);
        }
        });

    return true;
}
void WeatherSystem::ProcessMsg(MulNX::Message& msg) {
    switch (msg.type) {
    case "Game/NewRound"_hash: {
        this->hParticle = {};
        break;
    }
    }
}
void WeatherSystem::OnStage() {
    if (!this->hParticle.Valid()) {
        auto pawn = this->CS2Entitys->GetLocalPlayerPawnEx();
        if(!pawn)return;
        auto CS2Global = this->CS2->CSGlobalVars;
        if (!CS2Global)return;
        auto name = MulNX::Memory::ReadString(CS2Global->map_name_short);
        if (!name)return;
        if (name.value().contains("<empty>"))return;
        if (MulNX::MRead(&CS2Global->curtime) < 5.0f)return;

        if (!ResourceSystem::ins->IsResourceReachable(path)) {
            ins->FindModule<ResourceSystem>()->PreCache(path);
        }
        this->hParticle = ParticleManager::ins->CreateParticleHandle(path, 2, 0ll, 0ll, 0ll, 0);
    }

    DirectX::XMFLOAT3 positios{ 0,0,0 };
    this->hParticle.Update(0, &positios, 0);

    DirectX::XMFLOAT3 bmin{ -3000.f, -3000.f, 1000.f }, bmax{ 3000.f, 3000.f, 1500.f };
    this->hParticle.Update(1, &bmin, 0);
    this->hParticle.Update(2, &bmax, 0);

    DirectX::XMFLOAT3 emitRate = { 2000.0f, 0, 0 };
    this->hParticle.Update(3, &emitRate, 0);

    DirectX::XMFLOAT3 curlStrength = { 0, 0, 0 };
    this->hParticle.Update(4, &curlStrength, 0);

    DirectX::XMFLOAT3 color = { 1.0, 1.0, 1.0 };
    this->hParticle.Update(5, &color, 0);

    
    DirectX::XMFLOAT3 size = { 0.1f, 0, 0 };
    this->hParticle.Update(6, &size, 0);
    DirectX::XMFLOAT3 opacity = { 0.2f,0.0f,0.0f };
    this->hParticle.Update(7, &opacity, 0);


    DirectX::XMFLOAT3 glowIntensity = { 0.15f, 0, 0 };
    this->hParticle.Update(8, &glowIntensity, 0);
    DirectX::XMFLOAT3 glowOpacity = { 0.1f,0.0f,0.0f };
    this->hParticle.Update(9, &glowOpacity, 0);

    DirectX::XMFLOAT3 gravity = { 0, 0, -1000 };
    this->hParticle.Update(10, &gravity, 0);
    
    // 11 LazyCull 的速度阈值（X 有效），落地停住才进入计时
    DirectX::XMFLOAT3 cullSpeed = { 12.0f, 0, 0 };
    this->hParticle.Update(11, &cullSpeed, 0);
    // 12 慢下来之后存活的秒数
    DirectX::XMFLOAT3 cullTime = { 3.0f, 0, 0 };
    this->hParticle.Update(12, &cullTime, 0);
    // 13 VISIBILITY_GATE：预留性填充
    DirectX::XMFLOAT3 visibilityGate = { 1.0f, 0, 0 };
    this->hParticle.Update(13, &visibilityGate, 0);

    // 14/15 预留槽，一律写零
    DirectX::XMFLOAT3 reservedForce = { 0, 0, 0 };
    DirectX::XMFLOAT3 reservedDiag = { 0, 0, 0 };
    this->hParticle.Update(14, &reservedForce, 0);
    this->hParticle.Update(15, &reservedDiag, 0);
}