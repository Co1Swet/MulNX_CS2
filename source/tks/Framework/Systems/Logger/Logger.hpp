#pragma once
#include <tks/Framework/Core/Module/Module.hpp>
#include <tks/ThirdParty/queue/blockingconcurrentqueue.h>
#include <fstream>

namespace tks {
    class Logger final :public tks::Module<Logger> {
        fs::path logPath{};
        std::ofstream target{};

        std::string lineFmt{};
        std::string kInfo{};
        std::string kSucc{};
        std::string kWarning{};
        std::string kError{};

        std::string PraseLevel(Level level);
        tks::MsgType MakeMsgType(Level level);
    public:
        moodycamel::BlockingConcurrentQueue<LogEntry>logs{};
        bool Init();
        void Log();
    };
}