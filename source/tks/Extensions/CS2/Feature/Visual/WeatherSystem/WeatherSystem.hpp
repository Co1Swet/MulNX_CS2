#pragma once
#include <Intro/CSModuleBase.hpp>
#include <Mirror/ParticleManager/ParticleManager.hpp>
#include <tks/Framework/Systems/VarReflSystem/VarReflMixin.hpp>

class WeatherSystem final :public CSModule<WeatherSystem> {
    ParticleManager::HandleParticle hParticle{};
    MulReflBool(enable, false);

    MulReflFloat(positionX, 0.0f);
    MulReflFloat(positionY, 0.0f);
    MulReflFloat(positionZ, 0.0f);

    MulReflFloat(boundsMinX, -2500.0f);
    MulReflFloat(boundsMinY, -2500.0f);
    MulReflFloat(boundsMinZ, 1000.0f);
    MulReflFloat(boundsMaxX, 2500.0f);
    MulReflFloat(boundsMaxY, 2500.0f);
    MulReflFloat(boundsMaxZ, 1500.0f);

    MulReflFloat(emitRate, 500.0f);
    MulReflFloat(curlStrength, 0.0f);
    MulReflFloat(colorR, 1.0f);
    MulReflFloat(colorG, 1.0f);
    MulReflFloat(colorB, 1.0f);
    MulReflFloat(size, 0.1f);
    MulReflFloat(opacity, 0.2f);
    MulReflFloat(glowIntensity, 0.15f);
    MulReflFloat(glowOpacity, 0.1f);
    MulReflFloat(gravityZ, -1000.0f);
    MulReflFloat(cullSpeed, 12.0f);
    MulReflFloat(cullTime, 3.0f);
    MulReflFloat(visibilityGate, 1.0f);

    bool Init()override;
    void ProcessMsg(tks::Message& msg)override;
    void OnStage();
    void Menu();
};