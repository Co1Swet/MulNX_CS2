#pragma once
#include <Feature/DemoSystem/DemoSystem.hpp>
#include "DemMergePass/DemMergePass.hpp"
#include "DemSortPass/DemSortPass.hpp"

class DemRecordPassManager final :public DemModule<DemRecordPassManager> {
    DemSortPass* pDemSortPass = nullptr;
    DemMergePass* pDemMergePass = nullptr;

    // UI设置焦点flag
    std::atomic<bool> setFocus = false;

    std::unordered_map<std::string, std::vector<Demo::Record::Task>> bufferTasks{};

    MulReflBool(autoConcat, false);

    void Window();
    bool Init()override;
    void ProcessMsg(MulNX::Message& msg);

    void AddTask(Demo::Record::Task&& task);
    void OnRemove(MulNX::Message& msg);
    void OnRemovePass(MulNX::Message& msg);

    void OnCommitAll(MulNX::Message& msg);
    void OnCommit(MulNX::Message& msg);
    void Commit(std::vector<Demo::Record::Task>&& rTasks, const bool autoRecord,
        std::shared_ptr<Demo::Record::Token> token, const bool autoConcat, const bool isLast)const;
    
    void OnTaskEnd(MulNX::Message& msg);
    void OnTokenDestroy(Demo::Record::Token* token);
};