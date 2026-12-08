#include "MapState.hpp"

void MapState::Menu() {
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
            auto [set, rSet] = MulNX::Message::Create<MulNX::NetExt>("MapRemap/Set"_hash);
            rSet->str1 = rawMap;
            rSet->str2 = targetAddonID;
            rSet->str3 = targetMapName;
            this->PublishAsync(std::move(set));
        }
    }
}

bool MapState::Init() {
    (*this)
        .SubscribeAsync("MapRemap/Set")
        ;

    this->UIRegisterCallback("UI.3DVision", [this](auto&&...) {
        this->Menu();
        });

    this->SendTask("Update", "CSControl", [this] {
        this->Update();
        return true;
        });

    return true;
}
void MapState::ProcessMsg(MulNX::Message& msg) {
    switch (msg.type) {
    case "MapRemap/Set"_hash: {
        auto pNetExt = msg.asp.get<MulNX::NetExt>();
        if (!pNetExt)return this->LogError("载荷异常");
        std::unique_lock lock(this->smutex);
        RemapInfo info{};
        info.enable = true;
        info.rawMapName = pNetExt->str1;
        info.targetAddonID = pNetExt->str2;
        info.targetMapName = pNetExt->str3;
        this->remapInfos[pNetExt->str1]
            .push_back(std::make_shared<RemapInfo>(std::move(info)));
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