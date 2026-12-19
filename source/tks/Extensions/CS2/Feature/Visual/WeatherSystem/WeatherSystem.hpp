#pragma once
#include <Intro/CSModuleBase.hpp>
#include <Mirror/ParticleManager/ParticleManager.hpp>
#include <tks/Framework/Systems/VarReflSystem/VarReflMixin.hpp>

class WeatherSystem final :public CSModule<WeatherSystem> {
    ParticleManager::HandleParticle hParticle{};
    TKSRelfBool(enable, false);

    TKSRelfFloat(positionX, 0.0f);
    TKSRelfFloat(positionY, 0.0f);
    TKSRelfFloat(positionZ, 0.0f);

    TKSRelfFloat(boundsMinX, -2500.0f);
    TKSRelfFloat(boundsMinY, -2500.0f);
    TKSRelfFloat(boundsMinZ, 1000.0f);
    TKSRelfFloat(boundsMaxX, 2500.0f);
    TKSRelfFloat(boundsMaxY, 2500.0f);
    TKSRelfFloat(boundsMaxZ, 1500.0f);

    TKSRelfFloat(emitRate, 500.0f);
    TKSRelfFloat(curlStrength, 0.0f);
    TKSRelfFloat(colorR, 1.0f);
    TKSRelfFloat(colorG, 1.0f);
    TKSRelfFloat(colorB, 1.0f);
    TKSRelfFloat(size, 0.1f);
    TKSRelfFloat(opacity, 0.2f);
    TKSRelfFloat(glowIntensity, 0.15f);
    TKSRelfFloat(glowOpacity, 0.1f);
    TKSRelfFloat(gravityZ, -1000.0f);
    TKSRelfFloat(cullSpeed, 12.0f);
    TKSRelfFloat(cullTime, 3.0f);
    TKSRelfFloat(visibilityGate, 1.0f);

    bool Init()override;
    void ProcessMsg(tks::Message& msg)override;
    void OnStage();
    void Menu();
};