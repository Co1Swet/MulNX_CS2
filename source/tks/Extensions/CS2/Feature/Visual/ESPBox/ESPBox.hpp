#pragma once
#include <Intro/Intros.hpp>

class ESPBox final :public CSModule<ESPBox> {
    TKSRelfBool(enable, false);
    void Draw();
    bool Init()override;
};