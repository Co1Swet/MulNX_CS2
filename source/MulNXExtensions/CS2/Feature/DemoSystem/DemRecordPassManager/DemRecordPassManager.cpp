#include "DemRecordPassManager.hpp"
#include <MulNXUtils/Times.hpp>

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
            if (btn.Next("预览")) {

            }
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
        if (btn.Next("提交该批次任务")) {

        }
        ImGui::SameLine();
        if (btn.Next("移除该批次任务")) {

        }
    }
}

bool DemRecordPassManager::Init() {
    this->pDemSortPass = this->FindModule<DemSortPass>();
    this->pDemMergePass = this->FindModule<DemMergePass>();

    (*this)
        .SubscribeAsync("Demo/Record/Enqueue")
        .SubscribeAsync<size_t>("Demo/Record/Remove")
        .SubscribeAsync("Demo/Record/Clear")
        .SubscribeAsyncEx<bool, bool>("Demo/Record/Commit")
        .SubscribeAsync("Demo/Record/Commit/All")
        ;

    this->SubscribeSync("Demo/Record/Task/End", [this](MulNX::Message& msg) {
        this->OnTaskEnd(msg);
        });

    this->UIRegisterCallback("UI.Demos", [this](auto&&...) {
        this->Window();
        });

    this->SendTask("Update", "DemoSys", [this]() {
        this->Update();
        return true;
        });

    return true;
}

void DemRecordPassManager::ProcessMsg(MulNX::Message& msg) {
    switch (msg.type) {
    case "Demo/Record/Enqueue"_hash: {
        auto task = std::move(*msg.asp.get<Demo::Record::Task>());
        this->AddTask(std::move(task));
        break;
    }
    case "Demo/Record/Remove"_hash: {
        this->OnRemove(msg);
        break;
    }
    case "Demo/Record/Clear"_hash: {
        std::unique_lock lock(this->smutex);
        const size_t n = this->bufferTasks.size();
        this->bufferTasks.clear();
        this->LogInfo(std::format("清空缓冲队列，丢弃 {} 条任务", n));
        break;
    }
    case "Demo/Record/Commit/All"_hash: {
        this->OnCommitAll(msg);
        break;
    }
    case "Demo/Record/Commit"_hash: {
        this->OnCommit(msg);
        break;
    }
    }
}

void DemRecordPassManager::AddTask(Demo::Record::Task&& task) {
    std::unique_lock lock(this->smutex);

    this->setFocus.store(true, std::memory_order_release);

    auto name = task.demoName;
    if (name.empty())return this->LogError("不能入队空Demo名的录制任务！");

    auto dir = this->Path()->PathGetFromKey(task.kPath);
    if (!dir.has_value())return this->LogError(std::format("录制任务未携带有效的路径Key：{}", task.demoName));
    auto path = dir.value() / task.demoName;

    this->bufferTasks[path].push_back(std::move(task));
}

void DemRecordPassManager::OnRemove(MulNX::Message& msg) {
    std::unique_lock lock(this->smutex);

    auto pNetExt = msg.asp.get<MulNX::NetExt>();
    if (!pNetExt)return this->LogError("移除消息无有效的载荷");
    const auto& path = pNetExt->str1;
    auto it = this->bufferTasks.find(path);
    if (it == this->bufferTasks.end())return this->LogError("请求包含不存在的路径");

    auto& vec = it->second;

    auto&& [index] = msg.Access<size_t>();
    if (index >= vec.size())
        return this->LogError(std::format("请求移除缓冲区下标越界：index={}, size={}", index, vec.size()));
    this->LogInfo(std::format("移除缓冲任务：{}", vec[index].desc));
    vec.erase(vec.begin() + index);
}

void DemRecordPassManager::OnCommitAll(MulNX::Message& msg) {
    std::unique_lock lock(this->smutex);
    auto&& [autoRecord, forceConcat] = msg.Access<bool, bool>();
    auto taskMap = std::move(this->bufferTasks);
    this->bufferTasks = {};

    auto token = std::make_shared<Demo::Record::Token>([&](Demo::Record::Token* token) {
        this->OnTokenDestroy(token);
        });

    for (auto it = taskMap.begin();it != taskMap.end();++it) {
        auto isLast = (it == --taskMap.end());
        this->Commit(std::move(it->second), autoRecord,
            token, this->autoConcat.load() || forceConcat, isLast);
    }
}
void DemRecordPassManager::OnCommit(MulNX::Message& msg) {
    std::unique_lock lock(this->smutex);
    auto&& [autoRecord, forceConcat] = msg.Access<bool, bool>();
    auto pNetExt = msg.asp.get<MulNX::NetExt>();
    if (!pNetExt)return this->LogError("空载荷");

    const auto& path = pNetExt->str1;
    auto it = this->bufferTasks.find(path);
    if (it == this->bufferTasks.end())return this->LogError(std::format("未查找到需要提交的批次：{}", path));
    auto rTasks = std::move(it->second);
    this->bufferTasks.erase(it);

    if (rTasks.empty())return this->LogError("空提交");
    auto token = std::make_shared<Demo::Record::Token>([&](Demo::Record::Token* token) {
        this->OnTokenDestroy(token);
        });
    this->Commit(std::move(rTasks), autoRecord,
        token, this->autoConcat.load() || forceConcat, true);
}

void DemRecordPassManager::Commit(std::vector<Demo::Record::Task>&& rTasks,
    const bool autoRecord, std::shared_ptr<Demo::Record::Token> token,
    const bool autoConcat, const bool isLast)const {

    token->createdAt = std::chrono::system_clock::now();
    token->createdAtStr = MulNX::Time::ToTimestamp(token->createdAt);
    if (autoConcat) {
        token->concatTarget = this->Path()->PathGetForShared("Videos") / (token->createdAtStr + ".mp4");
    }

    // 分类：形态从 vector<Task> 转换为 vector<Pass>
    Demo::Record::Pass pass{};
    pass.rTasks = std::move(rTasks);

    pass.kPath = pass.rTasks.front().kPath;
    pass.demoFileName = pass.rTasks.front().demoName;

    this->pDemSortPass->ApplyPass(pass.rTasks); // 就地对每个 demo 的任务排序
    this->pDemMergePass->ApplyPass(pass.rTasks); // 依赖前一步的有序性
    this->pDemSortPass->ApplyPass(pass.rTasks); // 再跑一次排序

    auto [msg, rp] = MulNX::Message::Create<Demo::Record::Pass>("Demo/Pass/Commit"_hash);
    pass.token = token;
    *rp = std::move(pass);
    ++token->passCount;
    this->PublishAsync(std::move(msg));

    if (!isLast)return;
    this->LogInfo(std::format("已提交 {} 个 Record::Pass 到录制器", token->passCount));
    if (!autoRecord)return;
    this->PublishAsync("Demo/Pass/Start"_hash);
    this->LogInfo("根据设置自动触发录制");
}
void DemRecordPassManager::OnTaskEnd(MulNX::Message& msg) {
    auto&& [recordSucc, pPass, iIndex, drop, pOutputDir] =
        msg.Access<bool, const Demo::Record::Pass*, size_t, bool, const fs::path*>();

    auto token = pPass->token;
    const auto& task = pPass->rTasks.at(iIndex);

    if (!recordSucc) {
        this->LogError(std::format("{} 录制失败，不参与拼接", task.desc));
        return;
    }
    if (!token->concatTarget.has_value())return;

    auto [add, rp] = MulNX::Message::Create<MulNX::NetExt>("Media/Concat/Add"_hash);
    rp->str1 = token->concatTarget.value();
    rp->str2 = (*pOutputDir / (task.fileNameNoExt + ".mp4")).string();
    this->PublishAsync(std::move(add));

    return;
}
void DemRecordPassManager::OnTokenDestroy(Demo::Record::Token* token) {
    this->LogInfo(std::format("令牌正在析构！ID为：{}", token->createdAtStr));
    if (token->passCount == 0)return;
    if (!token->concatTarget.has_value())return;

    auto [msg, rp] = MulNX::Message::Create<MulNX::NetExt>("Media/Concat/End"_hash);
    rp->str1 = token->concatTarget.value();
    this->PublishAsync(std::move(msg));
}