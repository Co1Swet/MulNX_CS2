#pragma once
#include <Intro/CSModuleBase.hpp>
#include <Mirror/ParticleManager/ParticleManager.hpp>

class WeatherSystem final :public CSModule<WeatherSystem> {
    ParticleManager::HandleParticle hParticle{};

    bool Init()override;
    void OnStage();
};