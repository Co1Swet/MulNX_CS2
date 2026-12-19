#include <tks/Extensions/Win32Starter/Win32Starter.hpp>
#include <tks/Extensions/CS2Remoting/CS2Remotings.hpp>
#include <tks/App/CS2Injector/UIDocker/UIDocker.hpp>

// Main code
int main(int, char**) {
    try {
        // 创建核心
        auto coreOwner = tks::Framework::Core::Create("CS2Injector");
        auto& core = static_cast<tks::Framework::Core&>(*coreOwner);
        // 将模块句柄传递给核心，以便后续使用
        core.hMyOriginModule = GetModuleHandleW(NULL);
        // 注册所有模块
        core.ModuleManager()
            .CreateSystemModules()// 创建所有系统模块，这是框架运行的基础
            .CreateModule<Win32Starter>()
            .CreateModule<DLLInjectHelper>()
            .CreateModule<CS2HelperController>()
            .CreateModule<CS2BootLoader>()
            .CreateModule<UIDocker>()
            ;

        // 启动核心
        core.DrainBootstraps(&core);
        // 启动主循环
        auto pStarter = core.ModuleManager().FindModule<Win32Starter>();
        pStarter->Run();
        core.Driver().WaitEnd();
        return 0;
    }
    catch (const std::exception& e) {
        tks::ErrorTerminate("在启动时发生异常！异常描述：" + std::string(e.what()));
    }
    catch (...) {
        tks::ErrorTerminate("在启动时发生未知异常！");
    }
    return 0;
}