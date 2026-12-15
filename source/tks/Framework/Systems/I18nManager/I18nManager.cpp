#include "I18nManager.hpp"
#include <tks/Framework/Systems/Systems.hpp>
#include <tks/Framework/Base/yaml.hpp>
#include <stack>

tks::I18nManager::I18nManager() {
    this->pThis = this;
}

bool tks::I18nManager::Init() {
    auto path = this->Path()->PathGetForShared("Config");
    auto filePath = path / "lan.yaml";

    this->strings.clear();
    YAML::Node root = YAML::LoadFilePath(filePath);
    this->LoadYaml(root, {});
    
    this->LogSucc(I18n("sys.i18n.load_succ", filePath.string()));
    this->LogSucc(I18n("sys.i18n.load_nums", this->strings.size()));
    return true;
}

std::string I18n(const std::string& key) {
    return tks::I18nManager::pThis->Get(key);
}

void tks::I18nManager::LoadYaml(const YAML::Node& node, const std::string& key) {
    if (node.IsScalar()) {
        this->strings[key] = node.as<std::string>();
        return;
    }
    for (auto it = node.begin();it != node.end();++it) {
        auto full = key.empty()
            ? it->first.as<std::string>()
            : key + "." + it->first.as<std::string>();
        this->LoadYaml(it->second, full);
    }
}

const std::string& tks::I18nManager::Get(const std::string& key) {
    auto it = this->strings.find(key);
    if (it == this->strings.end())return key;
    return it->second;
}