#pragma once
#include <Intro/CSModuleBase.hpp>
#include <tks/Utils/WinExt/HookMixin.hpp>
#include <oleidl.h>

class HookWindow final : public tks::Module<HookWindow>, public HookMixin<HookWindow> {
    tks::UISystem* pUISystem = nullptr;
    HWND hCS2Wnd = nullptr;
    // 窗口过程钩子
    std::unique_ptr<tks::Hook> hkWndProc = nullptr;
    bool lastWantTextInput = false;
    bool CheckIme(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    void FixMouse(UINT& uMsg, LPARAM& lParam);
    tks::Hook::Then HandleWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    bool Init()override;
};