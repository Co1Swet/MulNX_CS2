#pragma once
#include <tks/Framework/Systems/UISystem/UICoordinator/UICoordinator.hpp>
#include <tks/Utils/WinExt/WIN32Msg/WIN32Msg.hpp>
#include <tks/ThirdParty/queue/concurrentqueue.h>

namespace tks {
    class UISystem final :public tks::Module<UISystem> {
        UICoordinator* pCoordinator = nullptr;        
        std::string strImguiIniPath;

        MulReflBool(rendEnable, false);
        MulReflBool(ifDrawMid, true);

        void LoadFont();
        void LoadStyle();
        void SaveStyle();

        bool Init()override;
        bool Deinit()override;
        void ProcessMsg(tks::Message& Msg)override;
    public:
        std::atomic<bool>WantCaptureMouse{ false };
        std::atomic<bool>WantTextInput{ false };
        moodycamel::ConcurrentQueue<tks::Win32::Msg4>winMsgs{};
        std::function<bool(void)>FrameBefore = nullptr;
        std::function<void(void)>FrameBehind = nullptr;

        void HandleUpdate();
        void Render();
    };
}