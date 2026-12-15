#pragma once
#include <tks/Core/Systems/UISystem/UICoordinator/UICoordinator.hpp>
#include <tks/Utils/WinExt/WIN32Msg/WIN32Msg.hpp>
#include <tks/ThirdParty/queue/concurrentqueue.h>

namespace MulNX {
    class UISystem final :public MulNX::Module<UISystem> {
        UICoordinator* pCoordinator = nullptr;        
        std::string strImguiIniPath;

        MulReflBool(rendEnable, false);
        MulReflBool(ifDrawMid, true);

        void LoadFont();
        void LoadStyle();
        void SaveStyle();

        bool Init()override;
        bool Deinit()override;
        void ProcessMsg(MulNX::Message& Msg)override;
    public:
        std::atomic<bool>WantCaptureMouse{ false };
        std::atomic<bool>WantTextInput{ false };
        moodycamel::ConcurrentQueue<MulNX::Win32::Msg4>winMsgs{};
        std::function<bool(void)>FrameBefore = nullptr;
        std::function<void(void)>FrameBehind = nullptr;

        void HandleUpdate();
        void Render();
    };
}