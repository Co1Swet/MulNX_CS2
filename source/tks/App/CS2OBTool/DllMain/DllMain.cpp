#include "DllMain.hpp"
#include <tks/App/CS2OBTool/UIDocker/UIDocker.hpp>
#include <tks/Extensions/GraphicsManager/Graphicses.hpp>
#include <tks/Extensions/WinBaseHooks/WinBaseHooks.hpp>
#include <tks/Extensions/CS2/CS2s.hpp>
#include <tks/Extensions/MediaSystem/Medias.hpp>
#include <tks/Extensions/TimeLiner/TimeLiner.hpp>
#include <tks/Extensions/TimeLiner/FlowClock/FlowClock.hpp>
#include <tks/Extensions/TimeLiner/TimeMarker/TimeMarkerManager.hpp>

static HANDLE hInitCompleteEvent = nullptr;
static HANDLE hUnloadReadyEvent = nullptr;
BOOL APIENTRY DllMain(HMODULE, DWORD, LPVOID) { return TRUE; }
void StartImpl(HMODULE& hModule) {
    using tks::Framework::CreateModule;

    hModule = GetModuleHandleW(L"CS2OBTool.dll");
    auto coreOwner = tks::Framework::Core::Create("CS2OBTool");
    auto& core = static_cast<tks::Framework::Core&>(*coreOwner);
    core.hMyOriginModule = hModule;
    core.ModuleManager()
        .CreateSystemModules()
        
        | CreateModule<DLLLoadDispatcher>
        | CreateModule<FileRedirector>
        | CreateModule<TimeLiner>
        | CreateModule<FlowClock>
        | CreateModule<TimeMarkerManager>

        // 图形组件
        | CreateModule<tks::ShaderCompiler>
        | CreateModule<tks::GraphicsManager>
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
        tks::ErrorTerminate("在启动时发生异常！异常描述：" + std::string(e.what()));
    }
    catch (...) {
        SetEvent(hInitCompleteEvent);
        tks::ErrorTerminate("在启动时发生未知异常！");
    }
    FreeLibraryAndExitThread(hModule, 0);
}
DWORD WINAPI TakeSense_Start(void*) {
    auto eventName = L"Local\\TakeSense_UnloadReady_" + std::to_wstring(GetCurrentProcessId());
    hUnloadReadyEvent = CreateEventW(NULL, TRUE, FALSE, eventName.c_str());
    if (hUnloadReadyEvent) ResetEvent(hUnloadReadyEvent);
    hInitCompleteEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    HANDLE hInitThread = CreateThread(NULL, 0, StartWrapper, NULL, 0, NULL);
    WaitForSingleObject(hInitCompleteEvent, INFINITE);
    return 0;
}