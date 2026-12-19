#pragma once
#include <tks/Framework/Systems/WebSocketManager/WebSocketMixin.hpp>
#include <CameraSystem/CameraSystem.hpp>
#include <CameraSystem/CamPack/CamPack.hpp>

class CamPackManager final :public CamSysModule<CamPackManager>, public WebSocketMixin<CamPackManager> {
    std::unordered_map<std::string, std::shared_ptr<CamPack>> camPacks{};

    TKSRelfBool(shortcutEnable, true);
    mutable std::atomic<bool> bKCPWindow = false;
    mutable std::atomic<tks::KeyCheckPack> bufKCPack{};

    std::shared_ptr<CamPack> pActiveCamPack = nullptr;
    std::shared_ptr<CamPack> pOperatingCamPack = nullptr;

    void CamPackDebugWindow()const;
    void UI()const;

    bool Init()override;
    void ProcessMsg(tks::Message& msg)override;

    std::shared_ptr<CamPack> FindCamPack(const std::string& name);

    bool CamPackDelete(const std::string& name);
    bool CamPackClearAll();
    bool CamPackCreate(const std::string& name);
    bool CamPackSave();
    bool CamPackRefresh();
    bool CamPackLoad(const fs::path& projectPath, const std::string& name);
    bool CamPackApply(const std::shared_ptr<CamPack> pCamPack);
public:
    bool Title()const;
    void Menu()const;
    void HandleUpdate();
};