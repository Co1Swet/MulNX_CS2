#pragma once
#include <tks/Framework/Framework.hpp>
#include <tks/Framework/Base/yaml.hpp>
#include <CameraSystem/CameraSystem.hpp>

class CamDrawer;

class FreeCameraPath final {
    std::vector<tks::Math::CameraKeyframe> keyframes{};
    std::string name{};
    bool dirty = false;
    // 开始时间（绝对）
    double startTime{};
    // 结束时间（绝对）
    double endTime{};
    double durationTime{};
public:
    std::atomic<bool> draw = false;
    
    inline bool IsDirty()const { return this->dirty; }

    inline double GetStartTime()const { return this->startTime; }
    inline double GetEndTime()const { return this->endTime; }
    inline double GetDurationTime()const { return this->durationTime; }

    explicit FreeCameraPath(const std::string& name) :
        name(name) {}

    void Refresh();

    void AddKeyframe(const tks::Math::CameraKeyframe& KeyFrame);
    std::expected<void, std::string> TryDeleteKeyframe(const size_t& index);
    void TimeNormalize();
    void Clear();

    const std::vector<tks::Math::CameraKeyframe>& GetKeyframes()const { return this->keyframes; }
    const tks::Math::CameraKeyframe& GetKeyFrame(const size_t& index)const;// 获取特定关键帧    

    std::expected<std::string, std::string> Save(const fs::path& folderPath);
    std::expected<std::string, std::string> Load(YAML::Node& root);

    bool Draw(CamDrawer* CamDrawer, const float* Matrix, const float WinWidth, const float WinHeight)const;

    const std::string& GetName()const;
    void ResetName(const std::string& name);

    enum class CalResult :int8_t {
        Before,
        In,
        Back,
        NoFrame
    };

    CalResult CalculateFrame(CameraSystemIO* IO)const;
};