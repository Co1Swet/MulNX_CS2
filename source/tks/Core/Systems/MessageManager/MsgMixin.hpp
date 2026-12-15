#pragma once
#include <tks/Core/Common/Cmd.hpp>
#include <source_location>
#include <type_traits>
#include <utility>

namespace MulNX {
    class MessageManager;

    namespace Detail {
        constexpr std::string_view ExtractFuncName(std::string_view fn) noexcept {
            if (auto p = fn.find('('); p != std::string_view::npos) fn = fn.substr(0, p); // 去参数
            if (auto p = fn.find('<'); p != std::string_view::npos) fn = fn.substr(0, p); // 去模板
            if (auto p = fn.rfind("::"); p != std::string_view::npos) fn = fn.substr(p + 2); // 去 ns:: / Class::
            if (auto p = fn.rfind(' '); p != std::string_view::npos) fn = fn.substr(p + 1); // 去返回类型
            return fn;
        }

        struct InitOnly {
            consteval InitOnly(std::source_location loc = std::source_location::current()) {
                if (ExtractFuncName(loc.function_name()) != "Init") {
                    throw "Subscribe* must be called from a function named 'Init'";
                }
            }
        };
    }

    template<typename T>
    class MsgMixin {
        T* This() { return static_cast<T*>(this); }
        MessageManager* pMsgManager = nullptr;

        template<typename Handler>
        static void InvokeSyncHandler(MulNX::Message& msg) {
            Handler{}(msg);
        }

    protected:
        MsgMixin() {
            This()->preInits.push_back([this]() {
                this->pMsgManager = This()->FindModule<MessageManager>();
                This()->msgChannel = this->pMsgManager->GetMessageChannel(this->pMsgManager->CreateMessageChannel());
                return true;
                });
        }
    public:
        // 异步消息
        constexpr auto& SubscribeAsync(const std::string& msgType, Detail::InitOnly = {}) {
            This()->msgChannel->SubscribeAsync(msgType);
            auto full = std::format("{}  Args: <void>", msgType);
            This()->LogSucc(std::format("异步消息订阅：{}", full));
            return *this;
        }

        template<typename... Args>
        constexpr auto& SubscribeAsync(const std::string& msgType, Detail::InitOnly = {}) {
            if constexpr (sizeof...(Args) == 1 && std::is_same_v<void, std::tuple_element_t<0, std::tuple<Args...>>>) {
                auto h = [](MulNX::Message& msg, std::string_view raw) {return; };
                This()->msgChannel->SubscribeAsync(msgType, std::move(h));
                auto full = std::format("{} Also Externed With Args: <void>", msgType);
                This()->LogSucc(std::format("异步消息订阅：{}", full));
            }
            else {
                auto h = MulNX::CreateFiller<Args...>();
                auto typeDesc = MulNX::GetTypeString<Args...>();
                This()->msgChannel->SubscribeAsync(msgType, std::move(h));
                auto full = std::format("{} Also Externed With Args: {}", msgType, typeDesc);
                This()->LogSucc(std::format("异步消息订阅{}", full));
            }
            return *this;
        }
        template<typename... PodArgs>
        constexpr auto& SubscribeAsyncEx(const std::string& msgType, Detail::InitOnly = {}) {
            auto handler = MulNX::MakeExFiller<PodArgs...>();
            This()->msgChannel->SubscribeAsync(msgType, std::move(handler));

            auto full = std::format("{} Ex With PodArgs: {}",
                msgType, MulNX::GetTypeString<PodArgs...>());
            This()->LogSucc(std::format("异步消息订阅：{}", full));
            return *this;
        }

        void PublishAsync(MulNX::Message&& msg)const {
            this->pMsgManager->PublishAsync(std::move(msg));
        }
        void PublishAsync(MulNX::MsgType msg)const {
            this->pMsgManager->PublishAsync(MulNX::Message(msg));
        }

        // 同步消息
        using MSCB = void(*)(MulNX::Message&);
        template<typename Handler>
        constexpr auto& SubscribeSync(const std::string& msgType, Handler&& handle, Detail::InitOnly = {}) {
            using HandlerType = std::remove_cvref_t<Handler>;
            MSCB callback;
            if constexpr (std::is_function_v<HandlerType> ||
                (std::is_pointer_v<HandlerType> &&
                    std::is_function_v<std::remove_pointer_t<HandlerType>>)) {
                callback = std::forward<Handler>(handle);
            }
            else {
                static_assert(std::is_empty_v<HandlerType> && std::is_default_constructible_v<HandlerType>,
                    "SubscribeSync requires a function pointer or a captureless callable");
                callback = &InvokeSyncHandler<HandlerType>;
            }
            this->pMsgManager->SubscribeSync(msgType, std::move(callback));
            This()->LogSucc(std::format("同步消息订阅：{}", msgType));
            return *this;
        }

        void PublishSync(MulNX::Message& msg)const {
            this->pMsgManager->PublishSync(msg);
        }
        void PublishSync(MulNX::MsgType msg)const {
            auto m = MulNX::Message(msg);
            this->pMsgManager->PublishSync(m);
        }
    };
}