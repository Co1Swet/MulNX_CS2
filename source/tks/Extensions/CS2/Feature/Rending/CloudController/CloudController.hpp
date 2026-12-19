#pragma once
#include <Mirror/SceneSystem/SceneSystem.hpp>

class CloudController final :public CSModule<CloudController> {
    TKSRelfBool(hideCloud, false);
    TKSRelfBool(hideSun, false);

    void Menu();
    bool Init()override;
public:
    bool NeedHide(const char* matName);
};