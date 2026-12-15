#pragma once
#include <tks/Framework/Common/MulNXHandle.hpp>
#include <tks/Framework/Common/Message.hpp>
#include <tks/Framework/Config/Config.hpp>
#include <tks/ThirdParty/queue/concurrentqueue.h>

namespace tks {
	class MessageChannel final {
		friend class IMessageManager;
		friend class MessageManager;
		MessageManager* MsgManager = nullptr;
		//自身句柄
		MulNXHandle hChannel{};
        moodycamel::ConcurrentQueue<tks::Message>Messages;
    public:
		MessageChannel(MessageManager* MsgManager);
        MessageChannel& SubscribeAsync(const std::string& MsgType, std::function<void(tks::Message&, std::string_view)>&& makingHandler = nullptr);
		bool PushMessage(Message&& Msg);
		bool PullMessage(Message& OutMsg);
		bool HasMessage()const;
		MulNXHandle GetHandle()const;
	};
}