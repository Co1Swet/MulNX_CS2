#include "MapState.hpp"
#include <algorithm>
#include <tks/Core/Base/yaml.hpp>

bool MapState::LoadPresets() {
    try {
        const auto path = this->PathGet("Config") / "MapRemapPresets.yaml";
        if (!fs::exists(path)) {
            this->LogWarning(std::format("地图替换预设文件不存在：{}", path.string()));
            return true;
        }

        const auto root = YAML::LoadFilePath(path);
        const auto yamlRemaps = root["remaps"];
        if (!yamlRemaps || !yamlRemaps.IsSequence()) {
            throw std::runtime_error("顶层字段 remaps 必须是序列");
        }

        std::unique_lock lock(this->smutex);
        size_t loadedCount = 0;
        for (const auto& yamlRemap : yamlRemaps) {
            if (!yamlRemap.IsMap()) {
                throw std::runtime_error("remap 条目必须是映射");
            }

            RemapInfo remap{};
            remap.rawMapName = yamlRemap["rawMapName"].as<std::string>();
            remap.targetAddonID = yamlRemap["targetAddonID"].as<std::string>();
            remap.targetMapName = yamlRemap["targetMapName"].as<std::string>();
            remap.enable = yamlRemap["enabled"].as<bool>();
            if (remap.rawMapName.empty() || remap.targetAddonID.empty() || remap.targetMapName.empty()) {
                throw std::runtime_error("remap 条目包含空的地图或Addon字段");
            }
            auto& remaps = this->remapInfos[remap.rawMapName];
            auto existing = std::find_if(remaps.begin(), remaps.end(), [&](const auto& info) {
                return info->targetAddonID == remap.targetAddonID
                    && info->targetMapName == remap.targetMapName;
            });
            if (existing != remaps.end()) {
                (*existing)->enable = remap.enable;
                ++loadedCount;
                continue;
            }
            remaps.push_back(std::make_shared<RemapInfo>(std::move(remap)));
            ++loadedCount;
        }
        this->LogInfo(std::format("已从 {} 加载 {} 条地图替换预设", path.string(), loadedCount));
        return true;
    }
    catch (const std::exception& e) {
        this->LogError(std::format("加载地图替换预设失败：{}", e.what()));
        return false;
    }
}

void MapState::Menu() const {
    if (ImGui::CollapsingHeader("地图替换")) {
        static std::string rawMap{};
        ImGui::InputText("原始地图名", &rawMap);
        static std::string targetAddonID{};
        ImGui::InputText("目标Addon号", &targetAddonID);
        static std::string targetMapName{};
        ImGui::InputText("目标地图名", &targetMapName);

        if (ImGui::Button("设置")) {
            if (rawMap.empty() || targetAddonID.empty() || targetMapName.empty()) {
                this->LogError("原始地图名或Addon号或地图名不能为空！");
                return;
            }
            auto [set, ext] = MulNX::Message::Create<MulNX::NetExt>("MapRemap/Set"_hash);
            ext->str1 = rawMap;
            ext->str2 = targetAddonID;
            ext->str3 = targetMapName;
            auto&& [enabled] = set.Access<bool>();
            enabled = true;
            this->PublishAsync(std::move(set));
        }

        auto publishRemap = [this](const RemapInfo& info, bool enabled) {
            auto [set, ext] = MulNX::Message::Create<MulNX::NetExt>("MapRemap/Set"_hash);
            ext->str1 = info.rawMapName;
            ext->str2 = info.targetAddonID;
            ext->str3 = info.targetMapName;
            auto&& [value] = set.Access<bool>();
            value = enabled;
            this->PublishAsync(std::move(set));
        };

        std::shared_lock lock(this->smutex);
        for (const auto& [rawMapName, remaps] : this->remapInfos) {
            if (!ImGui::TreeNode(rawMapName.c_str())) {
                continue;
            }

            for (size_t i = 0; i < remaps.size(); ++i) {
                const auto& remap = *remaps[i];
                ImGui::PushID(static_cast<int>(i));
                bool enabled = remap.enable;
                if (ImGui::Checkbox(remap.targetMapName.c_str(), &enabled)) {
                    publishRemap(remap, enabled);
                }
                ImGui::SameLine();
                ImGui::TextDisabled("Addon %s", remap.targetAddonID.c_str());
                ImGui::PopID();
            }
            ImGui::TreePop();
        }
    }
}

bool MapState::Init() {
    if (!this->LoadPresets()) {
        this->LogWarning("地图替换预设加载失败，仍可通过界面手动添加映射");
    }

    (*this)
        .SubscribeAsync("MapRemap/Set")
        ;

    this->UIRegisterCallback("UI.Vision", [](auto&&...) {
        ins->Menu();
        });

    this->SendTask("Update", "CSControl", [] {
        ins->Update();
        return true;
        });

    return true;
}
void MapState::ProcessMsg(MulNX::Message& msg) {
    switch (msg.type) {
    case "MapRemap/Set"_hash: {
        auto pNetExt = msg.asp.get<MulNX::NetExt>();
        if (!pNetExt)return this->LogError("载荷异常");
        auto&& [enabled] = msg.Access<bool>();
        std::unique_lock lock(this->smutex);
        auto& remaps = this->remapInfos[pNetExt->str1];
        auto it = std::find_if(remaps.begin(), remaps.end(), [&](const auto& remap) {
            return remap->targetAddonID == pNetExt->str2
                && remap->targetMapName == pNetExt->str3;
        });
        if (it != remaps.end()) {
            (*it)->enable = enabled;
            break;
        }

        auto info = std::make_shared<RemapInfo>();
        info->enable = enabled;
        info->rawMapName = pNetExt->str1;
        info->targetAddonID = pNetExt->str2;
        info->targetMapName = pNetExt->str3;
        remaps.push_back(std::move(info));
        break;
    }
    }
}

std::shared_ptr<const MapState::RemapInfo> MapState::GetRemapInfo(const std::string& rawMapName) {
    if (rawMapName == "<empty>")return nullptr;
    std::shared_lock lock(this->smutex);
    auto it = this->remapInfos.find(rawMapName);
    if (it == this->remapInfos.end())return nullptr;
    for (const auto& info : it->second) {
        if (info->enable)return info;
    }
    return nullptr;
}