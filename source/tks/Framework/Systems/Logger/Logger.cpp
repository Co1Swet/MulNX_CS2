#include "Logger.hpp"
#include <tks/Framework/Core/Core.hpp>
#include <tks/Framework/Systems/Systems.hpp>
#include <format>

bool tks::Logger::Init() {
    this->logPath = this->Path()->PathGetForShared("Log") / ("Log_" + this->Core->GetOriginName() + ".txt");
    this->target = std::ofstream(this->logPath.wstring(), std::ios::out | std::ios::binary | std::ios::trunc);
    if (!this->target) {
        tks::ErrorTerminate("Cannot Wirte Log!");
    }
    this->target << I18n("log.new") << std::endl;

    this->lineFmt = I18n("log.fmt");

    this->kInfo = I18n("log.info");
    this->kSucc = I18n("log.succ");
    this->kWarning = I18n("log.warning");
    this->kError = I18n("log.error");

    this->ImCreateTask("Log", "Loging", []()->bool {
        ins->Log();
        return true;
        });

    return true;
}

std::string tks::Logger::PraseLevel(tks::Level level) {
    switch (level) {
    case tks::Level::Info: {
        return this->kInfo;
    }
    case tks::Level::Succ: {
        return this->kSucc;
    }
    case tks::Level::Warning: {
        return this->kWarning;
    }
    case tks::Level::Error: {
        return this->kError;
    }
    default: {
        tks::ErrorTerminate("错误日志等级！");
    }
    }
}
tks::MsgType tks::Logger::MakeMsgType(tks::Level level) {
    switch (level) {
    case tks::Level::Info: {
        return "Log/Info"_hash;
    }
    case tks::Level::Succ: {
        return "Log/Succ"_hash;
    }
    case tks::Level::Warning: {
        return "Log/Warning"_hash;
    }
    case tks::Level::Error: {
        return "Log/Error"_hash;
    }
    default: {
        return 0;
    }
    }
}

void tks::Logger::Log() {
    // 批量取出当前队列中所有日志
    std::vector<tks::LogEntry> batch;
    batch.reserve(256); // 预分配空间，减少扩容开销

    tks::LogEntry log;
    while (this->logs.wait_dequeue_timed(log, 200)) {
        batch.push_back(std::move(log));
    }

    if (batch.empty()) return;

    // 按时间戳升序排序，还原真实事件顺序
    std::sort(batch.begin(), batch.end(),
        [](const tks::LogEntry& a, const tks::LogEntry& b) {
            return a.timestamp_us < b.timestamp_us;
        });

    // 依次格式化并写入文件
    for (auto& entry : batch) {
        const auto& moduleName = entry.pModule->GetNameView();
        std::string rawMsg = std::move(entry.raw);
        auto eventTime = tks::FromUnixUs(entry.timestamp_us);
        std::string levelStr = this->PraseLevel(entry.level);

        auto file = fs::path(entry.where.file_name()).filename().string();
        auto lineNum = entry.where.line();

        std::istringstream iss(rawMsg);
        std::string line;
        while (std::getline(iss, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (line.empty()) continue;

            std::string formatted = std::vformat(
                this->lineFmt,
                std::make_format_args(
                    eventTime,                    // {0}
                    levelStr,                     // {1}
                    moduleName,                   // {2}
                    line,                         // {3} 消息文本
                    file,                         // {4} 文件名
                    lineNum                       // {5} 行号
                )
            );

            this->target << formatted << '\n';

            tks::MsgType type = this->MakeMsgType(entry.level);
            auto [msg, rp] = tks::Message::Create<tks::NetExt>(type);
            rp->str1 = std::move(formatted);
            this->PublishAsync(std::move(msg));
        }
    }
    // 直接刷盘应该问题不大
    this->target.flush();
}