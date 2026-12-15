#include "CSReShadeBridge.hpp"
#include <string_view>

static CCSReShadeBridge CSReShadeBridge;

void CreateInterface(const char* name, ICSReShadeBridge** ppInterface) {
    if (std::string_view(CSReShadeBridge.GetImplName()) != std::string_view(name))return;
    *ppInterface = &CSReShadeBridge;
    return;
}

void RegisterEvents() {
    reshade::register_event<reshade::addon_event::reshade_begin_effects>([](reshade::api::effect_runtime* runtime,
        reshade::api::command_list* cmd_list,
        reshade::api::resource_view rtv,
        reshade::api::resource_view rtv_srgb) {
            CSReShadeBridge.OnBeginEffects(runtime, cmd_list, rtv, rtv_srgb);
        });
    
    reshade::register_event<reshade::addon_event::reshade_finish_effects>([](reshade::api::effect_runtime* runtime,
        reshade::api::command_list* cmd_list,
        reshade::api::resource_view rtv,
        reshade::api::resource_view rtv_srgb) {
            CSReShadeBridge.OnFinishEffects(runtime, cmd_list, rtv, rtv_srgb);
        });

    reshade::register_event<reshade::addon_event::reshade_present>([](reshade::api::effect_runtime* runtime) {
        CSReShadeBridge.OnPresent(runtime);
        });
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD fdwReason, LPVOID lpReserved) {
    switch (fdwReason) {
    case DLL_PROCESS_ATTACH: {
        if (!reshade::register_addon(hModule)) {
            return FALSE;
        }
        RegisterEvents();
        break;
    }
    case DLL_PROCESS_DETACH:
        reshade::unregister_addon(hModule);
        break;
    }
    return TRUE;
}
