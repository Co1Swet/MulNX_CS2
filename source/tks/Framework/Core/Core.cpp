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
        return ins->driverOwner->DrainBootstraps(std::addressof(*ins));
        });
    this->preInits.push_back([]() {
        ins->LogSucc("核心就绪");
        ins->LogInfo(TKSVersion);
        return true;
        });

    this->postInits.clear();
}
tks::GlobalModuleOwner tks::Framework::Core::Create(std::string&& coreName) {
    return tks::Framework::Core::StartLifetime(std::move(coreName));
}
tks::Framework::Driver& tks::Framework::Core::Driver() {
    return static_cast<tks::Framework::Driver&>(*this->driverOwner.get());
}
tks::Framework::ModuleManager& tks::Framework::Core::ModuleManager() {
    return static_cast<tks::Framework::ModuleManager&>(*this->moduleManagerOwner.get());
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