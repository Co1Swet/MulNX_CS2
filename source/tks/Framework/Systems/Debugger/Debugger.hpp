#pragma once
#include <tks/Framework/Common/Message.hpp>
#include <tks/Framework/Core/Module/Module.hpp>
#include <deque>

namespace tks {
    class Debugger final :public tks::Module<Debugger> {
        std::string kInfo{};
        std::string kSucc{};
        std::string kWarning{};
        std::string kError{};
        std::deque<std::string> debugMsg{};

        TKSRelfInt(maxMsgCount, 1000);
        TKSRelfBool(showWhenError, true);
        TKSRelfBool(autoScroll, true);
        
        std::atomic<bool> needAutoScroll = false;

        void Window();
        void DeMe();

        void AddMsg(std::string&& fmtted);
        void ResetMaxMsgCount(const int Max);

		bool Init()override;
		void ProcessMsg(tks::Message& Msg)override;        
	};
}