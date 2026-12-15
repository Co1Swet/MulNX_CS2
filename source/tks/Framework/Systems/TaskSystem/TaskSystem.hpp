#pragma once
#include <tks/Framework/Core/Module/Module.hpp>
#include <tks/ThirdParty/queue/concurrentqueue.h>

namespace tks {
    class Worker {
        std::vector<Task>tasks{};
    public:
        std::jthread t{};
        moodycamel::ConcurrentQueue<Task>queue{};
        std::string name{};
        void Start();
    };

    class TaskSystem final :public Module<TaskSystem> {
        MessageManager* pMessageManager = nullptr;
        std::unordered_map<std::string, std::unique_ptr<Worker>>workers{};
        bool Init()override;
        bool Deinit()override;
        void ProcessMsg(tks::Message& msg)override;
    public:
        void HandleAddTask(tks::Task&& msg);
    };
}