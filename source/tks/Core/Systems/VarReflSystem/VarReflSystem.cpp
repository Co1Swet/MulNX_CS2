#include "VarReflSystem.hpp"
#include <tks/Core/Base/yaml.hpp>
#include <tks/Core/Core/Core.hpp>
#include <tks/Core/Systems/Systems.hpp>

static YAML::Node config{};

MulNX::VarReflSystem::VarReflSystem() {
    this->bootstraps.push_back([]() {
        ins->pthCfg = ins->Path()->PathGetForShared("Config") /
            std::format("{}_Refl.yaml", ins->Core->GetOriginName());

        try {
            config = YAML::LoadFilePath(ins->pthCfg);
        }
        catch (const std::exception& e) {
            ins->LogError(std::format("文件加载失败，无法执行反序列化：{}", e.what()));
        }
        return true;
        });
}

bool MulNX::VarReflSystem::Init() {

    (*this)
        .SubscribeAsyncEx<void>("VarRefl/Override")
        .SubscribeAsyncEx<void>("VarRefl/Save")
        ;

    this->SubscribeSync("System/Init/End", [](auto&&...) {
        ins->LogInfo(std::format("共创建 {} 个可反射变量，并从配置文件中加载初始值成功 {} 个",
            ins->reflVars.size(), ins->successCount));
        });

    this->SendTask("Update", "MulNXMain", []() {
        ins->Update();
        return true;
        });

    return true;
}
void MulNX::VarReflSystem::ProcessMsg(MulNX::Message& msg) {
    switch (msg.type) {
    case "VarRefl/Override"_hash: {
        auto pNetExt = msg.asp.get<MulNX::NetExt>();
        if (!pNetExt) {
            this->LogError(std::format("VarRefl/Override 缺乏 NetExt 负载"));
            break;
        }
        const auto& key = pNetExt->str1;
        const auto& strValue = pNetExt->str2;
        this->TrySetVarValue(key, strValue);
        break;
    }
    case "VarRefl/Save"_hash: {
        this->SaveVars();
        break;
    }
    }
}

bool MulNX::VarReflSystem::Register(std::unique_ptr<IReflVar> var) {
    auto name = var->GetFullKey();
    YAML::Node node = config[name];
    if (node && node.IsDefined() && node.IsScalar()) {
        if (var->StringToValue(node.Scalar())) {
            ++this->successCount;
        }
    }
    this->reflVars.push_back(std::move(var));
    this->nameToIndex[name] = this->reflVars.size() - 1;
    return true;
}

void MulNX::VarReflSystem::TrySetVarValue(const std::string& key, const std::string& value) {
    auto it = this->nameToIndex.find(key);
    if (it == this->nameToIndex.end())return this->LogError(std::format("查找不到 key：{}", key));
    auto& pVar = this->reflVars[it->second];
    auto r = pVar->StringToValue(value);
    if (r) {
        this->LogSucc(std::format("设置 {} 值为 {}", key, value));
    }
    else {
        this->LogError(std::format("设置 {} 值为 {} 时失败", key, value));
    }
}

void MulNX::VarReflSystem::SaveVars()const {
    this->LogInfo("正在执行变量序列化");
    YAML::Node root;
    std::ofstream fout(this->pthCfg.wstring());
    uint64_t succ = 0;
    for (auto& var : this->reflVars) {
        try {
            auto valueString = var->ValueToString();
            root[var->GetFullKey()] = valueString;
            ++succ;
        }
        catch (const std::exception& e) {
            this->LogError(e.what());
        }
    }
    fout << root;
    if (succ == this->reflVars.size()) {
        this->LogSucc(std::format("成功序列化反射变量 {} 个到 {}", succ, this->pthCfg.string()));
    }
    else {
        this->LogWarning(std::format("成功序列化反射变量 {} 个到 {}，失败 {} 个",
            succ, this->pthCfg.string(), this->reflVars.size()));
    }
}

bool MulNX::VarReflSystem::Deinit() {
    this->SaveVars();
    return true;
}
