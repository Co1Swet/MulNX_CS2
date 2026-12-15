#pragma once
#include <Feature/DemoSystem/DemoSystem.hpp>
#include <Feature/Record/RecordingScheduler/RecordingScheduler.hpp>
#include <deque>

class DemoRecorder final : public DemModule<DemoRecorder> {
    RecordingScheduler* pRecordingScheduler = nullptr;
    std::atomic<bool> moduleActive = false;
    fs::path dirOutput{};
    std::string subOutput = "default";

    std::deque<std::shared_ptr<Demo::Record::Pass>> recordPasses{};

    std::atomic<std::shared_ptr<const Demo::Record::Pass>> currentPass{};
    std::atomic<int> indexTask = -1;

    tks::CoTask EnsurePassChange();
    tks::CoTask GoNextTask(std::optional<std::pair<std::shared_ptr<const Demo::Record::Pass>, size_t>>& out);
    tks::CoTask Main();
    tks::CoTask OnLoop();
    tks::CoTask RecordOne(const Demo::Record::Task& rTask, bool& recordSucc, const fs::path& outputDir)const;

    void Window()const;
    bool Init()override;
    void ProcessMsg(tks::Message& msg)override;
};