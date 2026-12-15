#pragma once
#include <tks/Framework/Core/Core.hpp>
#include <tks/Framework/Core/Module/Module.hpp>

namespace tks::Framework {
    class Driver :public tks::Module<Driver> {
        std::mutex endMtx;
        std::condition_variable cv;
        bool endFlag = false;
        bool Init()override;
    public:
        Driver();
        bool BootstrapFramework();
        // 调用并阻塞当前线程直到关闭
        void WaitEnd();
    };
}