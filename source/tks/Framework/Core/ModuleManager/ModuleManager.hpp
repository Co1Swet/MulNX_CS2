#pragma once
#include <tks/Framework/Core/Module/Module.hpp>
#include <map>

class ModuleInfo {
public:
    std::vector<std::pair<std::string_view, MulNXHandle>> Info;
};

namespace tks::Framework {
    class ModuleManager final :public tks::Module<ModuleManager> {
        std::unordered_map<std::string_view, MulNXHandle> nameToHandleMap{};
        std::map<MulNXHandle, tks::GlobalModuleOwner> modules{};

        bool Init()override;
        bool Deinit()override;
        void ProcessMsg(tks::Message& msg)override;
        bool RegisteModule(tks::GlobalModuleOwner module);
    public:
        // 创建模块
        template<tks::IsModule T>
        ModuleManager& CreateModule() {
            if (!this->RegisteModule(T::StartLifetime()))
                throw std::runtime_error("Failed to register global module");
            return *this;
        }
        ModuleManager& CreateSystemModules();
        // 根据名称获取模块指针
        tks::IModule* FindModuleFromString(const std::string& name);
        // 按类型查找模块
        template<typename T>
        T* FindModuleFromString(const std::string& name) {
            return static_cast<T*>(this->FindModuleFromString(name));
        }

        // 初始化最后部分使用
        bool BootstrapSystems();
        bool ModulesInit();
        void DeinitModules();
    };

    template<tks::IsModule T>
    inline ModuleManager& CreateModule(ModuleManager& manager) {
        return manager.CreateModule<T>();
    }

    inline ModuleManager& operator|(ModuleManager& manager, ModuleManager& (*pipeline)(ModuleManager&)) {
        return pipeline(manager);
    }
}