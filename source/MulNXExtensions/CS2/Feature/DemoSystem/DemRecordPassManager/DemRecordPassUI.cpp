#include "DemRecordPassManager.hpp"

void DemRecordPassManager::Window() {
    auto w = MulNX::UI::RAIIWindow("预备录制队列");
    if (this->setFocus.load(std::memory_order_acquire)) {
        ImGui::SetWindowFocus("预备录制队列");
        this->setFocus.store(false, std::memory_order_release);
    }
    if (!w || !w.ShouldDraw())return;

    MulNX::UI::Checkbox("录制完成后自动拼接", this->autoConcat);
    ImGui::Separator();

    if (ImGui::Button("清空队列")) {
        this->PublishAsync("Demo/Record/Clear"_hash);
    }

    if (ImGui::Button("提交所有任务")) {
        MulNX::Message msg("Demo/Record/Commit/Demo"_hash);
        auto&& [autoRecord, forceConcat] = msg.Access<bool, bool>();
        autoRecord = false;forceConcat = false;
        this->PublishAsync(std::move(msg));
        ImGui::SetWindowFocus("录制执行");
    }
    ImGui::SameLine();
    if (ImGui::Button("提交所有任务并开始录制")) {
        MulNX::Message msg("Demo/Record/Commit/Demo"_hash);
        auto&& [autoRecord, forceConcat] = msg.Access<bool, bool>();
        autoRecord = true;forceConcat = false;
        this->PublishAsync(std::move(msg));
        ImGui::SetWindowFocus("录制执行");
    }

    ImGui::SeparatorText("缓冲队列");
    auto btn = MulNX::UI::SmartButton(0);
    std::shared_lock lock(this->smutex);

    auto renderTasks = [&](const std::vector<Demo::Record::Task>& tasks, const std::string& path) {
        for (size_t i = 0;i < tasks.size();++i) {
            const auto& task = tasks[i];
            ImGui::Text("%s", task.desc.c_str());
            ImGui::SameLine();
            // if (btn.Next("预览")) {

            // }
            ImGui::SameLine();
            if (btn.Next("移除")) {
                auto [remove, rRemove] = MulNX::Message::Create<MulNX::NetExt>("Demo/Record/Remove"_hash);
                auto&& [index] = remove.Access<size_t>();
                rRemove->str1 = path;
                index = i;
                this->PublishAsync(std::move(remove));
            }
        }
        };

    for (const auto& [path, tasks] : this->bufferTasks) {
        auto pos = path.find_last_of("\\");
        if (pos >= path.size())continue;
        auto p = path.c_str();
        p += pos;

        ImGui::PushID(p);
        auto pop = scope_exit([&]() {
            ImGui::PopID();
            });

        if (ImGui::CollapsingHeader(p)) {
            renderTasks(tasks, path);
        }

        ImGui::Text("共 %d 个", tasks.size());
        ImGui::SameLine();
        if (btn.Next("提交该部分")) {
            auto [commit, rp] = MulNX::Message::Create<MulNX::NetExt>("Demo/Record/Commit"_hash);
            rp->str1 = path;
            auto&& [autoRecord, forceConcat] = commit.Access<bool, bool>();
            autoRecord = false;
            forceConcat = false;
            this->PublishAsync(std::move(commit));
            ImGui::SetWindowFocus("录制执行");
        }
        ImGui::SameLine();
        if (btn.Next("移除该部分")) {
            auto [remove, rp] = MulNX::Message::Create<MulNX::NetExt>("Demo/Record/RemovePass"_hash);
            rp->str1 = path;
            this->PublishAsync(std::move(remove));
        }
    }
}