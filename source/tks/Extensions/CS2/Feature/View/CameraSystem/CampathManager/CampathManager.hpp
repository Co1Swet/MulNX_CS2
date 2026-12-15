#pragma once
#include <CameraSystem/CameraSystem.hpp>
#include <CameraSystem/FreeCameraPath/FreeCameraPath.hpp>
#include <Support/SpatialProbeService/SpatialProbeService.hpp>
#include <Feature/DemoSystem/DemoSystem.hpp>

class CampathManager final : public CamSysModule<CampathManager>, public DemModuleMixin<CampathManager> {
    class CamDrawer* pCamDrawer = nullptr;
    SpatialProbeService* pSpatialProbeService = nullptr;
    mutable MulReflBool(drawTargetCam, true);

    std::unordered_map<std::string, std::shared_ptr<FreeCameraPath>> campaths;
    std::atomic<std::shared_ptr<FreeCameraPath>> pOperatingCampath = nullptr;

    void CampathShowOneLine(const FreeCameraPath* pCampath)const;
    void DebugUI(const FreeCameraPath* campath)const;
    void UI()const;

    bool Init()override;
    void ProcessMsg(MulNX::Message& msg)override;

    FreeCameraPath* CampathCreate(const std::string& name);
    bool CampathSaveAll();
    bool CampathLoad(const fs::path& pathCampath);
    // 返回true表示名称现在可用
    bool CampathDelete(const std::string& name);
    bool CampathClearAll();

    void ProcessModifyMsg(MulNX::Message& msg);
    void CampathGeneratePath(const std::string& name);
    void CampathGenerateKeyframes(FreeCameraPath& campath,
        const MulNX::Math::CameraKeyframe& startFrame,
        const MulNX::Math::CameraKeyframe& endFrame,
        const std::vector<DirectX::XMFLOAT3>& positions);
public:
    std::shared_ptr<FreeCameraPath> FindCampath(const std::string& name,
        std::source_location where = std::source_location::current());
    void Menu()const;
    void HandleUpdate();
};