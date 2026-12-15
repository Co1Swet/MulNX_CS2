#pragma once
#include <tks/Core/Common/MulNXHandle.hpp>
#include <tks/Core/Common/Message.hpp>
#include <tks/Core/Config/Config.hpp>
#include <tks/ThirdParty/queue/concurrentqueue.h>

namespace MulNX {
	class MessageChannel final {
		friend class IMessageManager;
		friend class MessageManager;
		MessageManager* MsgManager = nullptr;
		//自身句柄
		MulNXHandle hChannel{};
        moodycamel::ConcurrentQueue<MulNX::Message>Messages;
    public:
		MessageChannel(MessageManager* MsgManager);
        MessageChannel& SubscribeAsync(const std::string& MsgType, std::function<void(MulNX::Message&, std::string_view)>&& makingHandler = nullptr);
		bool PushMessage(Message&& Msg);
		bool PullMessage(Message& OutMsg);
		bool HasMessage()const;
		MulNXHandle GetHandle()const;
	};
}