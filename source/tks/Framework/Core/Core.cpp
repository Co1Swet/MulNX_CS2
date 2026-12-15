#include "Core.hpp"
#include "Driver/Driver.hpp"
#include "ModuleManager/ModuleManager.hpp"
#include <tks/Framework/Systems/Systems.hpp>

tks::Framework::Core::Core(std::string&& name) {
    this->originName = name;
    
    this->driverOwner = tks::Framework::Driver::StartLifetime();
    this->moduleManagerOwner = tks::Framework::ModuleManager::StartLifetime();

    this->bootstraps.push_back([]() {
        ins->LogInfo("核心引导中");
        return tks::Framework::Driver::ins->DrainBootstraps(std::addressof(*ins));
        });
    this->preInits.push_back([]() {
        ins->LogSucc("核心就绪");
        ins->LogInfo(MulNXVersion);
        return true;
        });

    this->postInits.clear();
}
tks::GlobalModuleOwner tks::Framework::Core::Create(std::string&& coreName) {
    return tks::Framework::Core::StartLifetime(std::move(coreName));
}
tks::Framework::Driver& tks::Framework::Core::Driver() {
    return tks::Framework::Driver::ins;
}
tks::Framework::ModuleManager& tks::Framework::Core::ModuleManager() {
    return tks::Framework::ModuleManager::ins;
}
// 专用初始化函数
bool tks::Framework::Core::Init() {

    return true;
}
const std::string& tks::Framework::Core::GetOriginName()const noexcept {
    return this->originName;
}
std::chrono::steady_clock::time_point tks::Framework::Core::GetCreateTime()const noexcept {
    return this->createTime;
}