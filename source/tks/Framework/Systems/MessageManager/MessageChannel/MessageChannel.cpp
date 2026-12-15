#include "MessageChannel.hpp"
#include <tks/Framework/Systems/MessageManager/MessageManager.hpp>

tks::MessageChannel::MessageChannel(MessageManager* MsgManager) {
	this->MsgManager = MsgManager;
}
tks::MessageChannel& tks::MessageChannel::SubscribeAsync(const std::string& MsgType, std::function<void(tks::Message&, std::string_view)>&& makingHandler) {
    this->MsgManager->SubscribeAsync(this, MsgType, std::move(makingHandler));
	return *this;
}
bool tks::MessageChannel::PullMessage(Message& OutMsg) {
    return this->Messages.try_dequeue(OutMsg);
}
bool tks::MessageChannel::PushMessage(Message&& Msg) {
    return this->Messages.enqueue(std::move(Msg));
}
bool tks::MessageChannel::HasMessage()const {
    return this->Messages.size_approx();
}

MulNXHandle tks::MessageChannel::GetHandle()const {
	return this->hChannel;
}