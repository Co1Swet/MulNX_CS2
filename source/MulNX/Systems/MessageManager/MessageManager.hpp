#pragma once
#include <MulNX/Core/Module/Module.hpp>
#include <MulNX/Common/Cmd.hpp>
#include "MessageChannel/MessageChannel.hpp"
#include <unordered_map>
#include <MulNXThirdParty/queue/blockingconcurrentqueue.h>

// 跨线程安全的消息管理器
// 管理整个系统消息的发送和接受
// 消息由发布者创建，经过发布后，生命周期的管理即委托给消息管理器

namespace MulNX {
    class MsgMeta {
    public:
        bool isAsync = false;
        std::string RawString;
        std::function<void(MulNX::Message&, std::string_view)>makingHandler;
    };
    class MessageManager final :public MulNX::Module<MessageManager> {
        friend MessageChannel;
        // 元数据
        std::unordered_map<MulNX::MsgType, MsgMeta>msgInfo{};

        std::unordered_map<MulNX::MsgType, std::vector<MessageChannel*>>asyncMap{};
        std::unordered_map<MulNXHandle, std::unique_ptr<MessageChannel>>asyncChannels;
        mutable moodycamel::BlockingConcurrentQueue<MulNX::Message> asyncMsgBuffer;
        std::unordered_map<MulNX::MsgType, std::vector<std::move_only_function<void(MulNX::Message&)>>>syncMap{};

        bool Init()override;
        bool AddMsgMeta(const std::string& type, size_t hashed, const bool isAsync = false,
            std::function<void(MulNX::Message&, std::string_view)>&& makingHandler = nullptr);
    public:
        std::atomic<bool> dispatchEnable = false;

        // 创建私有消息队列（但是生命周期仍然委托给消息管理器）
        MulNXHandle CreateMessageChannel();
        MessageChannel* GetMessageChannel(const MulNXHandle& hChannel)const;
        bool SubscribeAsync(MessageChannel* const pChannel, const std::string& type,
            std::function<void(MulNX::Message&, std::string_view)>&& makingHandler = nullptr);
        bool PublishAsync(Message&& msg)const;
        bool DispatchAsyncMsg()const;// 单次派发，返回true意味着还有消息
        bool HandleDispatch()const;

        bool SubscribeSync(const std::string& type, std::move_only_function<void(MulNX::Message&)> handle);
        bool PublishSync(MulNX::Message& msg)const;

        const std::unordered_map<MulNX::MsgType, MsgMeta>& GetMsgInfo()const {
            return this->msgInfo;
        }
    };
}