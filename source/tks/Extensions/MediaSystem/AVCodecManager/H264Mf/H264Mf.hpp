#pragma once
#include <tks/Extensions/MediaSystem/AVCodecManager/AVCodecManager.hpp>
#include <tks/Utils/StringCombo.hpp>

class H264Mf final : public MediaModule<H264Mf>, public VEncoderMixin<H264Mf> {
    TKSRelfStr(rate_control, "");
    StringCombo rateControlCombo{ { "cbr", "pc_vbr", "u_vbr", "quality", "ld_vbr", "g_vbr", "gld_vbr" } };
    TKSRelfStr(scenario, "");
    StringCombo scenarioCombo{ {
        "display_remoting", "video_conference", "archive", "live_streaming",
        "camera_record", "display_remoting_with_feature_map"
    } };
    TKSRelfInt(quality, -1);
    TKSRelfBool(hw_encoding, true);
    av::Codec codec{};
    std::atomic<bool> ok = false;

    bool IsAvailable() const override;
    void SettingsMenu() override;
    bool Init() override;
    av::Codec* GetAVCodec() override;
    av::PixelFormat GetPreferredPixelFormat() const override;
    av::Dictionary PrepareOpen(av::VideoEncoderContext* vEncoderContext) const override;
};