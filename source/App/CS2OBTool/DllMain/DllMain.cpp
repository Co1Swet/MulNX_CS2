#include "DllMain.hpp"
#include <App/CS2OBTool/UIDocker/UIDocker.hpp>
#include <MulNXExtensions/GraphicsManager/Graphicses.hpp>
#include <MulNXExtensions/WinBaseHooks/WinBaseHooks.hpp>
#include <MulNXExtensions/CS2/CS2s.hpp>
#include <MulNXExtensions/MediaSystem/Medias.hpp>
#include <MulNXExtensions/TimeLiner/TimeLiner.hpp>
#include <MulNXExtensions/TimeLiner/FlowClock/FlowClock.hpp>
#include <MulNXExtensions/TimeLiner/TimeMarker/TimeMarkerManager.hpp>

static HANDLE hInitCompleteEvent = nullptr;
static HANDLE hUnloadReadyEvent = nullptr;
BOOL APIENTRY DllMain(HMODULE, DWORD, LPVOID) { return TRUE; }
void StartImpl(HMODULE& hModule) {
    using MulNX::Core::CreateModule;

    hModule = GetModuleHandleW(L"CS2OBTool.dll");
    [[maybe_unused]] auto coreOwner = MulNX::Core::Core::Create("CS2OBTool");
    auto& core = MulNX::Core::Core::Ins();
    core.hMyOriginModule = hModule;
    core.ModuleManager()
        .CreateSystemModules()
        
        | CreateModule<DLLLoadDispatcher>
        | CreateModule<FileRedirector>
        | CreateModule<TimeLiner>
        | CreateModule<FlowClock>
        | CreateModule<TimeMarkerManager>

        // 图形组件
        | CreateModule<MulNX::ShaderCompiler>
        | CreateModule<MulNX::GraphicsManager>
        | CreateModule<ChromaKeyOverlay>

        | CreateCS2Modules

        // 音视频系统
        | CreateModule<MediaSystem>
        | CreateModule<MediaRunningState>
        | CreateModule<MediaParamManager>
        | CreateModule<OpenH264Encoder>
        | CreateModule<H264Nvenc>
        | CreateModule<H264Mf>
        | CreateModule<AVCodecManager>

        | CreateModule<AudioCapturer>
        | CreateModule<AEncodeHelper>

        | CreateModule<VCD3D11Manager>
        | CreateModule<BufferCopier>
        | CreateModule<TextureMapper>
        | CreateModule<VideoCapturer>
        | CreateModule<VEncodeController>

        | CreateModule<MediaRecorder>
        | CreateModule<MediaProcesser>

        // CS2 录制
        | CreateCS2RecordModules

        | CreateModule<UIDocker>
        ;
    
    // 启动核心
    core.DrainBootstraps(&core);
    SetEvent(hInitCompleteEvent);
    core.Driver().WaitEnd();
}
DWORD WINAPI StartWrapper(LPVOID lpParam) {
    HMODULE hModule;
    try {
        StartImpl(hModule);
        if (hUnloadReadyEvent) {
            SetEvent(hUnloadReadyEvent);
            CloseHandle(hUnloadReadyEvent);
        }
    }
    catch (std::exception& e) {
        SetEvent(hInitCompleteEvent);
        MulNX::ErrorTerminate("在启动时发生异常！异常描述：" + std::string(e.what()));
    }
    catch (...) {
        SetEvent(hInitCompleteEvent);
        MulNX::ErrorTerminate("在启动时发生未知异常！");
    }
    FreeLibraryAndExitThread(hModule, 0);
}
DWORD WINAPI MulNX_CS2_Start(void*) {
    auto eventName = L"Local\\MulNX_CS2_UnloadReady_" + std::to_wstring(GetCurrentProcessId());
    hUnloadReadyEvent = CreateEventW(NULL, TRUE, FALSE, eventName.c_str());
    if (hUnloadReadyEvent) ResetEvent(hUnloadReadyEvent);
    hInitCompleteEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    HANDLE hInitThread = CreateThread(NULL, 0, StartWrapper, NULL, 0, NULL);
    WaitForSingleObject(hInitCompleteEvent, INFINITE);
    return 0;
}