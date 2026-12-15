#include "CS2s.hpp"
#include "Intro/Intros.hpp"
#include "Mirror/Mirrors.hpp"
#include "Support/Supports.hpp"
#include "Feature/Features.hpp"
#include "Outro/Outros.hpp"

tks::Framework::ModuleManager& CreateCS2Modules(tks::Framework::ModuleManager& manager) {
    manager
        | CreateCS2IntroModules
        | CreateCS2MirrorModules
        | CreateCS2SupportModules
        | CreateCS2ViewModules
        | CreateCS2VisualModules
        | CreateCS2HUDModules
        | CreateCS2ModelModules
        | CreateCS2RendingModules
        | CreateCS2SoundModules
        | CreateCS2DemoModules
        | CreateCS2MapRemapModules
        | CreateCS2OutroModules
        | CreateCS2MiscModules
        ;

    return manager;
}