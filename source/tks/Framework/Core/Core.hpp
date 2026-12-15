#pragma once
#include <tks/Framework/Core/Module/Module.hpp>
#include <Memory>
#include <chrono>
#include <Windows.h>

namespace tks::Framework {
    class Driver;
    class ModuleManager;

    class Core final :public Module<Core> {
        tks::GlobalModuleOwner driverOwner{};
        tks::GlobalModuleOwner moduleManagerOwner{};
        std::string originName{};
        std::chrono::steady_clock::time_point createTime = std::chrono::steady_clock::now();

        Core() = delete;
        Core(const Core&) = delete;
        Core& operator=(const Core&) = delete;
        // 初始化
        bool Init()override;
    public:
        HMODULE hMyOriginModule = nullptr;   // 用于获取自身 DLL/EXE 的文件路径
        Core(std::string&& name);
        // 只允许被调用一次
        static tks::GlobalModuleOwner Create(std::string&& coreName);

        tks::Framework::Driver& Driver();
        ModuleManager& ModuleManager();

        const std::string& GetOriginName()const noexcept;
        std::chrono::steady_clock::time_point GetCreateTime()const noexcept;
    };
}