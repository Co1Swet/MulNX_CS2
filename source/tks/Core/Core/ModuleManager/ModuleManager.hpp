#pragma once
#include <tks/Core/Core/Module/Module.hpp>
#include <map>

class ModuleInfo {
public:
    std::vector<std::pair<std::string_view, MulNXHandle>> Info;
};

namespace MulNX::Core {
    class ModuleManager final :public MulNX::Module<ModuleManager> {
        std::unordered_map<std::string_view, MulNXHandle> nameToHandleMap{};
        std::map<MulNXHandle, MulNX::GlobalModuleOwner> modules{};

        bool Init()override;
        bool Deinit()override;
        void ProcessMsg(MulNX::Message& msg)override;
        bool RegisteModule(MulNX::GlobalModuleOwner module);
    public:
        // 创建模块
        template<MulNX::IsModule T>
        ModuleManager& CreateModule() {
            if (!this->RegisteModule(T::StartLifetime()))
                throw std::runtime_error("Failed to register global module");
            return *this;
        }
        ModuleManager& CreateSystemModules();
        // 根据名称获取模块指针
        MulNX::IModule* FindModuleFromString(const std::string& name);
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

    template<MulNX::IsModule T>
    inline ModuleManager& CreateModule(ModuleManager& manager) {
        return manager.CreateModule<T>();
    }

    inline ModuleManager& operator|(ModuleManager& manager, ModuleManager& (*pipeline)(ModuleManager&)) {
        return pipeline(manager);
    }
}