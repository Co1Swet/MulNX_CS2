#pragma once
#include <Intro/Intros.hpp>

class MapState final :public CSModule<MapState> {
    class RemapInfo {
    public:
        bool enable = false;
        std::string rawMapName{};
        std::string targetAddonID{};
        std::string targetMapName{};
    };
    std::unordered_map<std::string, std::vector<std::shared_ptr<RemapInfo>>> remapInfos{};

    void Menu() const;
    bool LoadPresets();
    bool Init()override;
    void ProcessMsg(MulNX::Message& msg)override;
public:
    std::shared_ptr<const RemapInfo> GetRemapInfo(const std::string& rawMapName);
};

template<typename T>
class RemapMixin {
    T* This() { return static_cast<T*>(this); }
protected:
    MapState* pMapState = nullptr;
    RemapMixin() {
        This()->preInits.push_back([this]() {
            this->pMapState = This()->FindModule<MapState>();
            return true;
            });
    }
};