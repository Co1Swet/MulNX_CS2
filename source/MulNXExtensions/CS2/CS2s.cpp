#include "CS2s.hpp"
#include "Mirror/Mirrors.hpp"
#include "Support/Supports.hpp"
#include "Feature/Features.hpp"
#include "Outro/Outros.hpp"

using MulNX::Core::CreateModule;

MulNX::Core::ModuleManager& CreateCS2Modules(MulNX::Core::ModuleManager& manager) {
    manager
        // 底层CS2支持
        | CreateModule<HookWindow>
        | CreateModule<HookD3D11>
        | CreateModule<CSController>

        // CS2 关键底层支持
        | CreateModule<GFuncBind>
        | CreateModule<HookDemo>
        | CreateModule<ClientEntitySystem>
        | CreateModule<BackgroundEntityScan>
        | CreateModule<HookConsole>
        | CreateModule<HookView>
        | CreateModule<HookEntitySystem>
        | CreateModule<HookGameEvents>
        | CreateModule<HookGSI>
        | CreateModule<HookMainLoop>
        // CS2 子系统镜像
        | CreateModule<CS2Hash>
        | CreateModule<ParticleManager>
        | CreateModule<MaterialSystem>
        | CreateModule<SceneSystem>
        | CreateModule<ResourceSystem>
        | CreateModule<ParticleSystemMgr>
        | CreateModule<VFileSystem>
        | CreateModule<CSDemoController>
        | CreateModule<CCStrike15ItemSystem>
        | CreateModule<CSInventoryManager>
        | CreateModule<ResponseSystemMgr>

        // CS2 自定义支持
        | CreateModule<ClientPanorama>
        | CreateModule<DamageRecorder>
        | CreateModule<ImGuiBinder>
        | CreateModule<ConsoleOutput>
        | CreateModule<TargetPicker>
        | CreateModule<TimeController>
        | CreateModule<NameController>
        | CreateModule<PlayerHub>
        | CreateModule<FileInjector>
        | CreateModule<SpatialProbeService>

        | CreateCS2ViewModules

        // CS2 视觉叠加功能模块
        | CreateModule<ESPBox>
        | CreateModule<ESPSkeleton>
        | CreateModule<SpecTargetUI>

        // CS2 视觉功能模块
        | CreateModule<GlowController>
        | CreateModule<PlayerFlashController>
        | CreateModule<SkyController>
        | CreateModule<TrailsController>
        | CreateModule<SmokeController>
        | CreateModule<TeamIDColorController>
        | CreateModule<TeamIDRenderController>
        | CreateModule<WeatherSystem>
        //| CreateModule<WorldDraw>

        // CS2 视觉（HUD）功能模块
        | CreateCS2HUDModules
        
        // CS2 模型相关模块
        | CreateModule<ViewModelController>
        | CreateModule<SkinConfigger>
        | CreateModule<SkinController>
        | CreateModule<SkinModelFixer>

        // CS2 渲染管线控制模块
        | CreateModule<CSReShadeController>
        | CreateModule<RendCtrlAPI>
        | CreateModule<RendCtrlCenter>
        | CreateModule<CloudController>

        // CS2 声音功能模块
        | CreateModule<AntiVoiceBan>
        | CreateModule<ReShowSpeaker>
        | CreateModule<SpeakingController>
        | CreateModule<HitSoundFix>
        | CreateModule<SoundCircleFix>
        | CreateModule<ThrowableVoiceFix>

        // CS2 Demo 相关模块
        | CreateCS2DemoModules

        // CS2 地图更换功能模块
        | CreateModule<MapState>
        | CreateModule<MapProto>
        | CreateModule<MapKeyValues>
        | CreateModule<MapManifest>
        | CreateModule<MapResource>

        // CS2 外围功能
        | CreateModule<MiniMap>
        | CreateModule<VirtualUser>
        | CreateModule<GameCfgManager>
        | CreateModule<GameSettingsManager>
        | CreateModule<HSI>
        | CreateModule<AutoCfgLoad>

        // CS2 杂项功能
        | CreateModule<EntityListScanner>
#ifdef _DEBUG
        | CreateModule<CS2Test>
#endif
        ;

    return manager;
}