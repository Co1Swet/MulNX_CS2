#include "Core.hpp"
#include "Driver/Driver.hpp"
#include "ModuleManager/ModuleManager.hpp"
#include <tks/Core/Systems/Systems.hpp>

MulNX::Core::Core::Core(std::string&& name) {
    this->originName = name;
    
    this->driverOwner = MulNX::Core::Driver::StartLifetime();
    this->moduleManagerOwner = MulNX::Core::ModuleManager::StartLifetime();

    this->bootstraps.push_back([]() {
        ins->LogInfo("核心引导中");
        return MulNX::Core::Driver::ins->DrainBootstraps(std::addressof(*ins));
        });
    this->preInits.push_back([]() {
        ins->LogSucc("核心就绪");
        ins->LogInfo(MulNXVersion);
        return true;
        });

    this->postInits.clear();
}
MulNX::GlobalModuleOwner MulNX::Core::Core::Create(std::string&& coreName) {
    return MulNX::Core::Core::StartLifetime(std::move(coreName));
}
MulNX::Core::Driver& MulNX::Core::Core::Driver() {
    return MulNX::Core::Driver::ins;
}
MulNX::Core::ModuleManager& MulNX::Core::Core::ModuleManager() {
    return MulNX::Core::ModuleManager::ins;
}
// 专用初始化函数
bool MulNX::Core::Core::Init() {

    return true;
}
const std::string& MulNX::Core::Core::GetOriginName()const noexcept {
    return this->originName;
}
std::chrono::steady_clock::time_point MulNX::Core::Core::GetCreateTime()const noexcept {
    return this->createTime;
}