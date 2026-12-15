#pragma once
#include <tks/Framework/Core/Module/IModule.hpp>
#include <tks/Framework/Common/Task.hpp>

namespace tks {
    class TaskSystem;

    template<typename T>
    class TaskMixin {
    private:
        TaskSystem* pTaskSys = nullptr;
        T* This() { return static_cast<T*>(this); }
    public:
        TaskMixin() {
            This()->preInits.push_back([this]() {
                this->pTaskSys = This()->FindModule<TaskSystem>();
                return true;
                });
        }

        void SendTask(std::string&& name, std::string&& targetWorker, std::function<bool()>&& Do) {
            auto fullName = std::format("{}::{}", This()->GetName(), std::move(name));
            This()->LogInfo(I18n("module.send_task", fullName, targetWorker));
            auto [msg, rp] = tks::Message::Create<tks::Task>("Task/Create"_hash,
                std::move(fullName), std::move(targetWorker), std::move(Do));
            This()->PublishAsync(std::move(msg));
        }
        void ImCreateTask(std::string&& name, std::string&& targetWorker, std::function<bool()>&& Do) {
            auto fullName = std::format("{}::{}", This()->GetName(), std::move(name));
            tks::Task task(std::move(fullName), std::move(targetWorker), std::move(Do));
            this->pTaskSys->HandleAddTask(std::move(task));
        }
    };
}