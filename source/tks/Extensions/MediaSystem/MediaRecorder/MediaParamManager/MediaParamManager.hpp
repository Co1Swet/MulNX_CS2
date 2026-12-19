#pragma once
#include <tks/Extensions/MediaSystem/MediaModuleBase.hpp>

class MediaParamManager :public MediaModule<MediaParamManager> {
    void Menu();
    bool Init()override;
public:
    TKSRelfInt(bitrate, 80'000'000);  // bps, CBR/VBR 时有效
    TKSRelfInt(maxBFrames, 0);           // 0=无 B 帧
    TKSRelfInt(gopSize, 0);           // 0=自动 = fps×2
    TKSRelfInt(width, 0);           // 0=原生
    TKSRelfInt(height, 0);           // 0=原生
    TKSRelfInt(targetFPS, 30);          // 0=不限制
};