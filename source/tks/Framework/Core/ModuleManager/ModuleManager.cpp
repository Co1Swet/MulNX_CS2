#include "ModuleManager.hpp"
#include <tks/Framework/Common/Message.hpp>
#include <tks/Framework/Core/Core.hpp>
#include <tks/Framework/Systems/Systems.hpp>
#include <tks/Framework/Systems/WebSocketManager/WebSocketManager.hpp>
#include <tks/Framework/Systems/SysController/SysController.hpp>
#include <ranges>

bool tks::Framework::ModuleManager::Init() {
    this->postDeinits.clear();

    (*this)
        .SubscribeAsync("ModuleManager/ModuleInfo/Request");

    this->SendTask("Update", "MulNXMain", []()->bool {
        ins->Update();
        return true;
        });
    return true;
}
void tks::Framework::ModuleManager::ProcessMsg(tks::Message& msg) {
    std::unique_lock lock(this->smutex);
    switch (msg.type) {
    case "ModuleManager/ModuleInfo/Request"_hash: {
        auto [response, rp] = tks::Message::Create<ModuleInfo>("ModuleManager/ModuleInfo/Response"_hash);
        for (const auto& [name, handle] : this->nameToHandleMap) {
            rp->Info.push_back(std::make_pair(name, handle));
        }
        this->PublishAsync(std::move(response));
    }
    }
}

bool tks::Framework::ModuleManager::RegisteModule(tks::GlobalModuleOwner module) {
    std::unique_lock lock(this->smutex);
    MulNXHandle hModule = MulNXHandle::CreateHandle();
    module->SetHandle(hModule);
    auto name = module->GetNameView();
    auto [moduleIt, inserted] = this->modules.emplace(hModule, std::move(module));
    if (!inserted) return false;
    try {
        this->nameToHandleMap[name] = hModule;
    }
    catch (...) {
        this->modules.erase(moduleIt);
        throw;
    }
    return true;
}
tks::Framework::ModuleManager& tks::Framework::ModuleManager::CreateSystemModules() {
    (*this)
        .CreateModule<tks::PathManager>()// 路径管理器模块
        .CreateModule<tks::I18nManager>()
        .CreateModule<tks::VarReflSystem>()// 消息管理器模块
        .CreateModule<tks::MessageManager>()// 消息管理器模块
        .CreateModule<tks::UICoordinator>()
        .CreateModule<tks::UISystem>()// UI系统模块
        .CreateModule<tks::TaskSystem>()// 任务系统
        .CreateModule<tks::Logger>()
        .CreateModule<tks::Debugger>()// 调试器模块
        .CreateModule<tks::InputSystem>()// 输入系统模块
        .CreateModule<ShortcutManager>()// 快捷键管理器模块
        .CreateModule<tks::GlobalVars>()// 全局变量模块
        .CreateModule<WebSocketManager>()
        .CreateModule<SysController>()
        ;

    return *this;
}
tks::IModule* tks::Framework::ModuleManager::FindModuleFromString(const std::string& name) {
    std::shared_lock lock(this->smutex);
    auto it = this->nameToHandleMap.find(name);
    if (it == this->nameToHandleMap.end()) {
        tks::ErrorTerminate(std::format("查找模块错误 : {}", name));
        return nullptr;
    }
    MulNXHandle HModule = it->second;
    auto it2 = this->modules.find(HModule);
    if (it2 == this->modules.end()) {
        tks::ErrorTerminate(std::format("查找模块错误 : {}", name));
        return nullptr;
    }
    return it2->second.get();
}
bool tks::Framework::ModuleManager::BootstrapSystems() {
    std::shared_lock lock(this->smutex);
    this->LogInfo("正在执行系统引导");
    for (auto& [hModule, pModule] : this->modules) {
        if (!pModule->DrainBootstraps(&*tks::Framework::Core::ins)) {
            tks::ErrorTerminate(std::format("在模块引导时出现错误，模块名：{}", pModule->GetNameView()));
            return false;
        }
    }
    this->LogSucc("引导完毕");
    return true;
}
bool tks::Framework::ModuleManager::ModulesInit() {
    std::shared_lock lock(this->smutex);
    for (auto& [hModule, pModule] : this->modules) {
        if (!pModule->EntryInit()) {
            tks::ErrorTerminate(std::format("在模块初始化时出现错误，模块名：{}", pModule->GetNameView()));
            return false;
        }
    }
    this->LogSucc(I18n("sys.inited_info", this->modules.size() + 3)); // 核心，驱动，自身
    return true;
}

void tks::Framework::ModuleManager::DeinitModules() {
    std::unique_lock lock(this->smutex);
    for (auto& [hModule, pModule] : this->modules | std::views::reverse) {
        if (pModule->GetNameView() == "TaskSystem")continue;
        if (!pModule->EntryDeinit()) {
            tks::ErrorTerminate(std::format("在模块关闭时出现错误，模块名：{}", pModule->GetNameView()));
        }
    }
    this->LogSucc(I18n("sys.bye"));
}

bool tks::Framework::ModuleManager::Deinit() {
    std::unique_lock lock(this->smutex);
    for (auto it = this->modules.rbegin();it != this->modules.rend();++it) {
        if (it->second->GetNameView() == "TaskSystem")continue;
        it->second.reset();
    }
    return true;
}