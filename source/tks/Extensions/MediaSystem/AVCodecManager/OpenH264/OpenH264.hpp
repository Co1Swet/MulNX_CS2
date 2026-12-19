#pragma once
#include <tks/Extensions/MediaSystem/AVCodecManager/AVCodecManager.hpp>
#include <tks/Utils/StringCombo.hpp>

class OpenH264Encoder final : public tks::Module<OpenH264Encoder>, public VEncoderMixin<OpenH264Encoder> {
    // 基础编码特性
    TKSRelfStr(profile, "");
    StringCombo profileCombo{ { "constrained_baseline", "main", "high" } };
    TKSRelfStr(coder, "");
    StringCombo coderCombo{ { "cavlc", "cabac" } };
    TKSRelfStr(loopfilter, "");
    StringCombo loopfilterCombo{ { "0", "1" } };

    // 码率控制
    TKSRelfStr(rc_mode, "");
    StringCombo rc_modeCombo{ { "off", "quality", "bitrate", "buffer", "timestamp" } };
    TKSRelfStr(allow_skip_frames, "");
    StringCombo allow_skip_framesCombo{ { "0", "1" } };

    // 切片 / 打包
    TKSRelfInt(max_nal_size, 0);

    av::Codec codec{};

    bool IsAvailable()const override;
    void SettingsMenu()override;
    bool Init()override;
    av::Codec* GetAVCodec()override;
    av::PixelFormat GetPreferredPixelFormat()const override;
    av::Dictionary PrepareOpen(av::VideoEncoderContext* vEncoderContext)const override;
};