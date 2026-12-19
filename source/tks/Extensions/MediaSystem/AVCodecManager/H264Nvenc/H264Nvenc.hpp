#pragma once
#include <tks/Extensions/MediaSystem/AVCodecManager/AVCodecManager.hpp>
#include <tks/Utils/StringCombo.hpp>

class H264Nvenc final : public MediaModule<H264Nvenc>, public VEncoderMixin<H264Nvenc> {
    StringCombo rcCombo{ { "cbr", "vbr", "constqp" } };
    TKSRelfStr(rc, "constqp");
    TKSRelfInt(preset, 3);
    TKSRelfInt(qp, 20);
    TKSRelfInt(qmax, 25);
    TKSRelfInt(lookahead, 0);
    TKSRelfInt(surfaces, 4);
    av::Codec codec{};
    std::atomic<bool> ok = false;

    bool IsAvailable() const override;
    void SettingsMenu() override;
    bool Init() override;
    av::Codec* GetAVCodec() override;
    av::PixelFormat GetPreferredPixelFormat()const override;
    av::Dictionary PrepareOpen(av::VideoEncoderContext* vEncoderContext) const override;
};