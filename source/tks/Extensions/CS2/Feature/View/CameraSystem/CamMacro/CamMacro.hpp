#pragma once
#include <tks/Framework/Framework.hpp>
#include <CameraSystem/FreeCameraPath/FreeCameraPath.hpp>

class WrapCampath {
public:
    std::string campathName;
    double offset = 0;
};

class CamMacro final {
    std::string name{};
    std::vector<WrapCampath> wrapCampaths;

    std::atomic<tks::KeyCheckPack> KCPack{};
    mutable bool dirty = false;
public:
    CamMacro(const std::string& name) :
        name(name) {
        this->dirty = true;
    }

    bool AddCampath(const std::string& name, const double offset);
    bool RemoveCampath(const std::string& campathName);
    inline const std::vector<WrapCampath>& GetVec()const { return this->wrapCampaths; }

    std::expected<std::string, std::string> Save(const fs::path& folderPath)const;
    std::expected<std::string, std::string> Load(YAML::Node& root);

    void Clear();
    void ResetName(std::string_view NewName);
    const std::string& GetName()const;
    std::string GetMsg();

    inline const std::atomic<tks::KeyCheckPack>& GetKeyCheckPack()const { return this->KCPack; }
    void SetKeyCheckPack(const tks::KeyCheckPack& KCPack);
};