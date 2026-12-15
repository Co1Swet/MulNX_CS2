#include "MessageManager.hpp"
#include "MessageChannel/MessageChannel.hpp"
#include <tks/Framework/Core/Core.hpp>
#include <tks/Framework/Systems/Systems.hpp>

bool tks::MessageManager::Init() {

    return true;
}

bool tks::MessageManager::AddMsgMeta(const std::string& type, size_t hashed, const bool isAsync,
    std::function<void(tks::Message&, std::string_view)>&& makingHandler) {
    std::unique_lock lock(this->smutex);
    auto& Meta = this->msgInfo[hashed];
    
    if (Meta.RawString.empty()) {
        Meta.RawString = type;
        Meta.isAsync = isAsync;
        Meta.makingHandler = std::move(makingHandler);
    }
    else if (Meta.RawString == type) {

    }
    else {
        tks::ErrorTerminate(
            std::string("哈希碰撞!"
                "\n想要声明的: " + type +
                "\n已有的: " + Meta.RawString));
    }
    return true;
}

// 创建私有消息队列（但是生命周期仍然委托给消息管理器）
MulNXHandle tks::MessageManager::CreateMessageChannel() {
    std::unique_ptr<MessageChannel> Channel = std::make_unique<MessageChannel>(this);
    MulNXHandle hChannel = MulNXHandle::CreateHandle();
    Channel->hChannel = hChannel;
    this->asyncChannels[hChannel] = std::move(Channel);
    return hChannel;
}
tks::MessageChannel* tks::MessageManager::GetMessageChannel(const MulNXHandle& hChannel)const {
    auto it = this->asyncChannels.find(hChannel);
    if (it == this->asyncChannels.end())return nullptr;
    return it->second.get();
}

bool tks::MessageManager::PublishAsync(Message&& msg)const {
    return this->asyncMsgBuffer.enqueue(std::move(msg));
}
bool tks::MessageManager::SubscribeAsync(MessageChannel* const pChannel, const std::string& type,
    std::function<void(tks::Message&, std::string_view)>&& makingHandler) {
    tks::MsgType hashed = tks::HashString(type);
    this->AddMsgMeta(type, hashed, true, std::move(makingHandler));
    this->asyncMap[hashed].push_back(pChannel);
    return true;
}

bool tks::MessageManager::DispatchAsyncMsg()const {
    tks::Message msg;
    if(!this->asyncMsgBuffer.wait_dequeue_timed(msg, 100000))return false;
    // 检查是否存在管道订阅者
    auto it = this->asyncMap.find(msg.type);
    if (it == this->asyncMap.end())return true;
    auto& vecSubscriber = it->second;
    size_t size = vecSubscriber.size();
    if (size == 0)return true;
    --size;
    // 按需复制
    for (size_t Index = 0; Index < size; ++Index) {
        // 其他订阅者使用克隆的消息
        vecSubscriber[Index]->PushMessage(Message(msg));
    }
    // 最后一个订阅者获得原始消息
    vecSubscriber[size]->PushMessage(std::move(msg));
    return true;
}

bool tks::MessageManager::HandleDispatch()const {
    if (!this->pGlobalVars->SystemReady.load()) {
        return true;
    }
    this->LogSucc("消息派发激活！");
    while (this->dispatchEnable.load(std::memory_order_acquire)) {
        this->DispatchAsyncMsg();
        continue;
    }
    return false;
}

bool tks::MessageManager::SubscribeSync(const std::string& type, MSCB handle) {
    tks::MsgType hashed = tks::HashString(type);
    this->AddMsgMeta(type, hashed);
    this->syncMap[hashed].push_back(std::move(handle));
    return true;
}

bool tks::MessageManager::PublishSync(tks::Message& msg)const {
    auto it = this->syncMap.find(msg.type);
    if (it == this->syncMap.end())return false;
    auto& subscribers = it->second;
    try {
        for (auto& subscriber : subscribers) {
            const_cast<MSCB&>(subscriber)(msg);
        }
    }
    catch (const std::exception& e) {
        tks::ErrorTerminate(e.what());
    }
    return true;
}