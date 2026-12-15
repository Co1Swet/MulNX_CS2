#pragma once
#include <tks/Framework/Framework.hpp>
#include <tks/Utils/WinExt/HookMixin.hpp>
#include <unordered_set>

class DLLLoadDispatcher final : public tks::Module<DLLLoadDispatcher>, public HookMixin<DLLLoadDispatcher> {
    // LoadLibrary 函数钩子（用于DLL注入检测）
    std::unique_ptr<tks::Hook> hkLoadLibraryExW = nullptr;
    std::unordered_set<std::string> targets{};// 要拦截的模块
    std::set<fs::path> loadedModules{}; // 记录已加载的模块路径，避免重复记录
    void OnModuleLoaded(tks::Message& msg);
    void DispatchModuleLoadMessage(const fs::path& modulePath);

    bool Init()override;
};