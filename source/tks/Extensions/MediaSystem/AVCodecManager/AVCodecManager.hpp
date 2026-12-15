#pragma once
#include <tks/Extensions/MediaSystem/MediaModuleBase.hpp>
#include <string_view>

namespace tks {
    class IVEncoder {
    public:
        IModule* pModuleFromIVEncoder = nullptr;
        virtual bool IsAvailable()const = 0;
        virtual const char* GetNotAvailableReason()const = 0;

        virtual av::Codec* GetAVCodec() = 0;
        virtual av::PixelFormat GetPreferredPixelFormat()const = 0;

        virtual av::Dictionary PrepareOpen(av::VideoEncoderContext* vEncoderContext)const = 0;
        
        virtual void SettingsMenu() = 0;
    };
}

class AVCodecManager final :public MediaModule<AVCodecManager> {
    std::vector<tks::IVEncoder*> encoders{};
    MulReflStr(currentEncoderName, "H264Nvenc");
    MulReflStr(encoderFallbackModuleNames, R"(["H264Nvenc","H264Mf","OpenH264Encoder"])");
    std::string selectionStatus;

    void Menu();

    void ResolveStartupSelection();
    tks::IVEncoder* FindEncoder(std::string_view name) const;
    bool Init()override;
public:
    void AddEncoder(tks::IVEncoder* pEncoder);
    tks::IVEncoder* GetCurrentVEncoder();
};

template<typename T>
class VEncoderMixin :public tks::IVEncoder {
    T* This() { return static_cast<T*>(this); }
    const T* This() const { return static_cast<const T*>(this); }
protected:
    AVCodecManager* pAVCodecManager = nullptr;
    std::string unavailableReason = "未提供不可用原因";

    VEncoderMixin() {
        this->pModuleFromIVEncoder = This();
        This()->preInits.push_back([this]() {
            this->pAVCodecManager = This()->FindModule<AVCodecManager>();
            this->pAVCodecManager->AddEncoder(this);
            return true;
            });
    }
public:
    inline const char* GetNotAvailableReason()const override {
        return this->unavailableReason.c_str();
    }
};