#pragma once
#include <tks/Core/Core/Module/IModule.hpp>
#include <tks/Core/Systems/UISystem/UINode/UINode.hpp>
#include <type_traits>
#include <utility>

namespace MulNX {

    template<typename T>
    class UIMixin {
        T* This() { return static_cast<T*>(this); }
        using UICB = void(*)(UICoordinator*, MulNX::Message* msg);

        template<typename Handler>
        static void InvokeUICallback(UICoordinator* uico, MulNX::Message* msg) {
            Handler{}(uico, msg);
        }

        template<typename Handler>
        static UICB MakeUICallback(Handler&& handler) {
            using HandlerType = std::remove_cvref_t<Handler>;
            if constexpr (std::is_function_v<HandlerType> ||
                (std::is_pointer_v<HandlerType> &&
                    std::is_function_v<std::remove_pointer_t<HandlerType>>)) {
                return std::forward<Handler>(handler);
            }
            else {
                static_assert(std::is_empty_v<HandlerType> && std::is_default_constructible_v<HandlerType>,
                    "UI callbacks must be function pointers or captureless callables");
                return &InvokeUICallback<HandlerType>;
            }
        }

        auto CreateUINode(std::string&& name, UICB&& func) {
            MulNX::UINode UINode = MulNX::UINode::Create(This());
            UINode.name = std::move(name);
            UINode.Render = std::move(func);
            return MulNX::Message::Create<MulNX::UINode>("UISystem/ModulePush"_hash, std::move(UINode));
        }
    public:
        template<typename Handler>
        void SendUIRoot(std::string_view name, Handler&& handler) {
            This()->LogInfo(std::format("发送UI节点：{}", name));
            UICB callback = MakeUICallback(std::forward<Handler>(handler));
            auto [msg, rp] = this->CreateUINode(std::string(name), std::move(callback));
            This()->PublishAsync(std::move(msg));
        }
        template<typename Handler>
        void UIRegisterBackground(std::string_view name, Handler&& handler) {
            This()->LogInfo(std::format("发送UI节点并作为背景：{}", name));
            UICB callback = MakeUICallback(std::forward<Handler>(handler));
            auto [msg, rp] = this->CreateUINode(std::string(name), std::move(callback));
            msg.type = "UISystem/ModulePush/Background"_hash;
            This()->PublishAsync(std::move(msg));
        }
        template<typename Handler>
        void UIRegisterCallback(const char* name, Handler&& handler) {
            MulNX::UINode UINode = MulNX::UINode::Create(This());
            UINode.name = std::string(name);
            UINode.Render = MakeUICallback(std::forward<Handler>(handler));
            auto [msg, pNode] = MulNX::Message::Create<MulNX::UINode>("UISystem/UICallback"_hash);
            *pNode = std::move(UINode);
            auto&& [target, str] = msg.Access<uint64_t, const char*>();
            target = MulNX::HashString(name);
            str = name;
            This()->PublishAsync(std::move(msg));
        }
    };
}