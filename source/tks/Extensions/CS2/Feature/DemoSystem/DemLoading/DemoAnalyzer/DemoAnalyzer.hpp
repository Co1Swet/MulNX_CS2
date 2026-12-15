#pragma once
#include <Feature/DemoSystem/DemoSystem.hpp>

class DemoAnalyzer final : public DemModule<DemoAnalyzer> {
    fs::path csdaPath;
    fs::path dirData;
    std::set<fs::path> analyzingSet;            // 正在分析的 demo 绝对路径

    tks::CoTask OnAnalyzeRequest(tks::Message& msg)noexcept;
    tks::CoTask HandleAnalyzeRequest(const std::string& key, const std::string& demoName, const fs::path& demoPath);
    tks::CoTask AnalyzeDemoWithCSDA(const std::string& key, const std::string& demoName, const fs::path& demoPath);

    bool Init()override;
    void ProcessMsg(tks::Message& msg)override;
};