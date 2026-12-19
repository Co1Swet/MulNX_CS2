#include "WeatherSystem.hpp"
#include <Mirror/ResourceSystem/ResourceSystem.hpp>
#include <tks/Framework/Base/UI/UI.hpp>

auto path = "particles/general/rain_around_final.vpcf";

void WeatherSystem::Menu() {
    if (!ImGui::CollapsingHeader("天气"))return;

    tks::UI::Checkbox("雨", this->enable);

    if (ImGui::Button("刷新天气粒子")) {
        this->PublishAsync("Weather/Refresh"_hash);
    }

    ImGui::SeparatorText("粒子位置");
    tks::UI::SliderFloat("位置 X", this->positionX, -5000.0f, 5000.0f);
    tks::UI::SliderFloat("位置 Y", this->positionY, -5000.0f, 5000.0f);
    tks::UI::SliderFloat("位置 Z", this->positionZ, -5000.0f, 5000.0f);

    ImGui::SeparatorText("发射范围");
    tks::UI::SliderFloat("最小 X", this->boundsMinX, -5000.0f, 5000.0f);
    tks::UI::SliderFloat("最小 Y", this->boundsMinY, -5000.0f, 5000.0f);
    tks::UI::SliderFloat("最小 Z", this->boundsMinZ, -5000.0f, 5000.0f);
    tks::UI::SliderFloat("最大 X", this->boundsMaxX, -5000.0f, 5000.0f);
    tks::UI::SliderFloat("最大 Y", this->boundsMaxY, -5000.0f, 5000.0f);
    tks::UI::SliderFloat("最大 Z", this->boundsMaxZ, -5000.0f, 5000.0f);

    ImGui::SeparatorText("粒子外观与物理");
    tks::UI::SliderFloat("发射速率", this->emitRate, 0.0f, 10000.0f);
    tks::UI::SliderFloat("卷曲强度", this->curlStrength, -1000.0f, 1000.0f);
    tks::UI::SliderFloat("颜色 R", this->colorR, 0.0f, 1.0f);
    tks::UI::SliderFloat("颜色 G", this->colorG, 0.0f, 1.0f);
    tks::UI::SliderFloat("颜色 B", this->colorB, 0.0f, 1.0f);
    tks::UI::SliderFloat("粒子尺寸", this->size, 0.0f, 10.0f);
    tks::UI::SliderFloat("不透明度", this->opacity, 0.0f, 1.0f);
    tks::UI::SliderFloat("发光强度", this->glowIntensity, 0.0f, 10.0f);
    tks::UI::SliderFloat("发光不透明度", this->glowOpacity, 0.0f, 1.0f);
    tks::UI::SliderFloat("重力 Z", this->gravityZ, -5000.0f, 5000.0f);
    tks::UI::SliderFloat("静止判定速度", this->cullSpeed, 0.0f, 100.0f);
    tks::UI::SliderFloat("静止后存活时间", this->cullTime, 0.0f, 60.0f);
}

bool WeatherSystem::Init() {
    (*this)
        .SubscribeAsync("Game/NewRound")
        .SubscribeAsync("Weather/Refresh")
        ;

    this->SubscribeSync("Hook/FrameStage/NetworkAnimationUpdate/Post", [](auto&&...) {
        try {
            ins->Update();
            ins->OnStage();
        }
        catch (const tks::Exception& e) {
            ins->LogError(e);
        }
        });

    this->UIRegisterCallback("UI.Vision", [](auto&&...) {
        ins->Menu();
        });

    return true;
}
void WeatherSystem::ProcessMsg(tks::Message& msg) {
    switch (msg.type) {
    case "Game/NewRound"_hash:
    case "Weather/Refresh"_hash: {
        this->hParticle = {};
        break;
    }
    }
}
void WeatherSystem::OnStage() {
    if (this->enable.load() == false)return;
    if (!this->hParticle.Valid()) {
        auto pawn = this->CS2Entitys->GetLocalPlayerPawnEx();
        if(!pawn)return;
        auto CS2Global = this->CS2->CSGlobalVars;
        if (!CS2Global)return;
        auto name = tks::Memory::ReadString(CS2Global->map_name_short);
        if (!name)return;
        if (name.value().contains("<empty>"))return;
        if (tks::MRead(&CS2Global->curtime) < 5.0f)return;

        if (!ResourceSystem::GetInstance().IsResourceReachable(path)) {
            ins->FindModule<ResourceSystem>()->PreCache(path);
        }
        this->hParticle = ParticleManager::GetInstance().CreateParticleHandle(path, 2, 0ll, 0ll, 0ll, 0);
    }
    if (!this->hParticle.Valid())return;

    DirectX::XMFLOAT3 cp2 = { 512.0f, 500.0f, 1000.0f };
    this->hParticle.Update(2, &cp2, 0);

    // DirectX::XMFLOAT3 positios{
    //     this->positionX.load(std::memory_order_acquire),
    //     this->positionY.load(std::memory_order_acquire),
    //     this->positionZ.load(std::memory_order_acquire)
    // };
    // this->hParticle.Update(0, &positios, 0);

    // DirectX::XMFLOAT3 bmin{
    //     this->boundsMinX.load(std::memory_order_acquire),
    //     this->boundsMinY.load(std::memory_order_acquire),
    //     this->boundsMinZ.load(std::memory_order_acquire)
    // };
    // DirectX::XMFLOAT3 bmax{
    //     this->boundsMaxX.load(std::memory_order_acquire),
    //     this->boundsMaxY.load(std::memory_order_acquire),
    //     this->boundsMaxZ.load(std::memory_order_acquire)
    // };
    // this->hParticle.Update(1, &bmin, 0);
    // this->hParticle.Update(2, &bmax, 0);

    // DirectX::XMFLOAT3 emitRate = { this->emitRate.load(std::memory_order_acquire), 0, 0 };
    // this->hParticle.Update(3, &emitRate, 0);

    // DirectX::XMFLOAT3 curlStrength = { this->curlStrength.load(std::memory_order_acquire), 0, 0 };
    // this->hParticle.Update(4, &curlStrength, 0);

    // DirectX::XMFLOAT3 color{
    //     this->colorR.load(std::memory_order_acquire),
    //     this->colorG.load(std::memory_order_acquire),
    //     this->colorB.load(std::memory_order_acquire)
    // };
    // this->hParticle.Update(5, &color, 0);

    
    // DirectX::XMFLOAT3 size = { this->size.load(std::memory_order_acquire), 0, 0 };
    // this->hParticle.Update(6, &size, 0);
    // DirectX::XMFLOAT3 opacity = { this->opacity.load(std::memory_order_acquire), 0.0f, 0.0f };
    // this->hParticle.Update(7, &opacity, 0);


    // DirectX::XMFLOAT3 glowIntensity = { this->glowIntensity.load(std::memory_order_acquire), 0, 0 };
    // this->hParticle.Update(8, &glowIntensity, 0);
    // DirectX::XMFLOAT3 glowOpacity = { this->glowOpacity.load(std::memory_order_acquire), 0.0f, 0.0f };
    // this->hParticle.Update(9, &glowOpacity, 0);

    // DirectX::XMFLOAT3 gravity = { 0, 0, this->gravityZ.load(std::memory_order_acquire) };
    // this->hParticle.Update(10, &gravity, 0);
    
    // // 11 LazyCull 的速度阈值（X 有效），落地停住才进入计时
    // DirectX::XMFLOAT3 cullSpeed = { this->cullSpeed.load(std::memory_order_acquire), 0, 0 };
    // this->hParticle.Update(11, &cullSpeed, 0);
    // // 12 慢下来之后存活的秒数
    // DirectX::XMFLOAT3 cullTime = { this->cullTime.load(std::memory_order_acquire), 0, 0 };
    // this->hParticle.Update(12, &cullTime, 0);
    // // 13 VISIBILITY_GATE：预留性填充
    // DirectX::XMFLOAT3 visibilityGate = { this->visibilityGate.load(std::memory_order_acquire), 0, 0 };
    // this->hParticle.Update(13, &visibilityGate, 0);

    // // 14/15 预留槽，一律写零
    // DirectX::XMFLOAT3 reservedForce = { 0, 0, 0 };
    // DirectX::XMFLOAT3 reservedDiag = { 0, 0, 0 };
    // this->hParticle.Update(14, &reservedForce, 0);
    // this->hParticle.Update(15, &reservedDiag, 0);
}