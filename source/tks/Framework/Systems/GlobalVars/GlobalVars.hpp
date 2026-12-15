#pragma once
#include <tks/Framework/Core/Module/Module.hpp>

namespace tks {
    class GlobalVars final :public Module<GlobalVars> {
		void PublishTickAll();
		void Tick();
	public:
        // 框架系统是否就绪
        std::atomic<bool>SystemReady = false;
        // 核心心跳
		std::atomic<uint32_t>CoreTick = 0;
        // 是否让部分高危错误直接引发崩溃
        std::atomic<bool>DangerousErrorShouldTerminate = false;

        std::atomic<int>windowX = 1920;
        std::atomic<int>windowY = 1080;
        std::atomic<int>renderX = 1920;
        std::atomic<int>renderY = 1080;

		bool Init()override;
		void Main();
	};
}