#include "ShortcutManager.hpp"
#include <tks/Framework/Base/yaml.hpp>
#include <tks/Framework/Systems/InputSystem/InputSystem.hpp>
#include <tks/Framework/Systems/PathManager/PathManager.hpp>
#include <tks/Framework/Systems/Logger/Logger.hpp>
#include <tks/Framework/Systems/MessageManager/MessageManager.hpp>

bool tks::ShortcutManager::Init() {
    auto path = this->PathGet("Config");
    auto config = YAML::LoadFilePath(path / "shortcut.yaml");

    // 读取顶层 name
    std::string configName = config["name"].as<std::string>();
    this->LogInfo("配置文件名称: " + configName);

    // 遍历 buttons 列表
    for (const auto& cButton : config["buttons"]) {
        auto name = cButton["name"].as<std::string>();
        auto KCP = cButton["KCP"].as<tks::KeyCheckPack>();
        this->buttons[name] = KCP;
    }

    // 遍历 binds 列表
    for (const auto& cBind : config["binds"]) {
        Bind bind;
        bind.desc = cBind["desc"].as<std::string>();
        bind.msg = cBind["msg"].as<std::string>();
        bind.KCP = cBind["KCP"].as<tks::KeyCheckPack>();
        this->binds.push_back(std::move(bind));
    }

    this->SendTask("Check", "MulNXMain", []() {
        ins->Check();
        return true;
        });

    return true;
}

void tks::ShortcutManager::Check() {
    for (const auto& bind : this->binds) {
        auto result = this->pInputSystem->CheckWithPack(bind.KCP);
        if (!result)continue;
        this->PublishAsync(tks::HashString(bind.msg));
    }
}

std::optional<tks::KeyCheckPack> tks::ShortcutManager::GetButton(const std::string& name)const {
    auto it = this->buttons.find(name);
    if (it == this->buttons.end())return std::nullopt;
    return it->second;
}