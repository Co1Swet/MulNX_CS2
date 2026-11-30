#include "CS2BootLoader.hpp"
#include <MulNX/Base/UI/UI.hpp>
#include <MulNX/Base/CharUtility/CharUtility.hpp>
#include <MulNX/Base/yaml.hpp>
#include <MulNXExtensions/CS2Remoting/CS2HelperController/CS2HelperController.hpp>
#include <commdlg.h>
#include <fstream>

VOID CS2BootLoader::Window(MulNX::UICoordinator* uico) {
    auto w = MulNX::UI::RAIIWindow("CS2 Boot Loader");
    if (!w)return;
    uico->CallbackCall("CS2BootLoad"_hash, nullptr);
    if (!w.ShouldDraw())return;

    std::unique_lock lock(this->smutex);

    ImGui::Text("当前游戏路径：%s", this->gamePath.load()->c_str());

    if (ImGui::Button("选择CS2磁盘路径")) {
        static wchar_t filePath[MAX_PATH] = {};
        OPENFILENAMEW ofn = {};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = GetActiveWindow();
        ofn.lpstrFilter = L"可执行文件\0*.exe\0所有文件\0*.*\0";
        ofn.lpstrFile = filePath;
        ofn.nMaxFile = MAX_PATH;
        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

        if (GetOpenFileNameW(&ofn)) {
            auto [msg, rp] = MulNX::Message::Create<MulNX::NetExt>("CS2BootLoader/PathUpdate"_hash);
            rp->str1 = MulNX::CharUtility::WToU8(filePath);
            this->PublishAsync(std::move(msg));
        }
    }

    std::shared_ptr<std::string> now = this->launchOptions.load();
    ImGui::InputText("当前启动参数", now.get(),
        ImGuiInputTextFlags_ReadOnly | ImGuiInputTextFlags_AutoSelectAll);

    static std::string buffer = *now;
    ImGui::InputText("启动项设置", &buffer);

    if (ImGui::Button("确认修改启动项")) {
        this->launchOptions.store(std::make_shared<std::string>(buffer));
    }

    ImGui::SeparatorText("警告");
    ImGui::TextColored(ImColor(255.0f, 0.0f, 0.0f), "警告：在打开游戏前，请保证Steam开启并关闭了其它所有游戏平台");
    ImGui::TextColored(ImColor(0.0f, 255.0f, 0.0f), "警告：在打开游戏前，请保证Steam开启并关闭了其它所有游戏平台");
    ImGui::TextColored(ImColor(0.0f, 0.0f, 255.0f), "警告：在打开游戏前，请保证Steam开启并关闭了其它所有游戏平台");
    if (ImGui::Button("启动游戏（-insecure 启动项将强制附加以使VAC关闭）")) {
        this->PublishAsync("CS2BootLoader/Launch"_hash);
    }
}

bool CS2BootLoader::Init() {
    this->pHelperController = this->FindModule<CS2HelperController>();

    (*this)
        .SubscribeAsync<void>("CS2BootLoader/Launch")
        .SubscribeAsync("CS2BootLoader/PathUpdate")
        ;

    auto configPath = this->PathGet("Config");
    auto autoCfg = YAML::LoadFilePath(configPath / "auto.yaml");
    auto autoLaunch = autoCfg["autoLaunch"].as<bool>();
#ifdef _DEBUG
    autoLaunch = true;
#endif
    if (autoLaunch) {
        this->PublishAsync("CS2BootLoader/Launch"_hash);
    }
    
    this->SendTask("Update", "MulNXMain", [this]()->bool {
        this->Update();
        return true;
        });

    this->SendUIRoot(this->GetName(), [this](auto uico, auto&&...) {return this->Window(uico);});

    return true;
}

void CS2BootLoader::ProcessMsg(MulNX::Message& msg) {
    switch (msg.type) {
    case "CS2BootLoader/Launch"_hash: {
        this->LaunchAndInject();
        break;
    }
    case "CS2BootLoader/PathUpdate"_hash: {
        auto* pNetExt = msg.asp.get<MulNX::NetExt>();
        this->gamePath = std::make_shared<std::string>(pNetExt->str1);
        break;
    }
    }
}

bool CS2BootLoader::LaunchAndInject()const {
    // 验证游戏路径
    ghc::filesystem::path gamePath{};
    std::wstring launchOptions{};
    {
        std::unique_lock lock(this->smutex);
        gamePath = fs::path(*this->gamePath.load());
        launchOptions = MulNX::CharUtility::U8ToW(*this->launchOptions.load());
    }
    
    if (gamePath.empty() || !fs::exists(gamePath)) {
        this->LogError(std::format("无效CS2路径: {}", gamePath.string()));
        return false;
    }

    if (gamePath.filename() != "cs2.exe") {
        this->LogError(std::format("指定的游戏路径不指向cs2.exe: {}", gamePath.string()));
        return false;
    }

    // 构建命令行参数
    std::wstring cmdLine = L"\"" + gamePath.wstring() + L"\"";
    cmdLine += L" -insecure ";// 强制insecure
    cmdLine += launchOptions;

    STARTUPINFOW si{ sizeof(si) };
    PROCESS_INFORMATION pi{};
    auto cleanup = scope_exit([&]() {
        if (pi.hThread)CloseHandle(pi.hThread);
        if (pi.hProcess)CloseHandle(pi.hProcess);
        });
    
    BOOL ok = CreateProcessW(nullptr, cmdLine.data(),
        nullptr, nullptr, FALSE,
        CREATE_SUSPENDED, // 挂起主线程
        nullptr, nullptr, &si, &pi);
    if (!ok) {
        this->LogError(std::format("创建CS2进程失败. Error: {}", GetLastError()));
        return false;
    }
#ifdef _DEBUG
    __debugbreak();
#endif
    if (!this->pHelperController->Remoting(pi))return false;

    // 恢复游戏主线程
    ResumeThread(pi.hThread);

    this->LogInfo(std::format("CS2启动并注入成功: {}", gamePath.string()));
    return true;
}