#include "Supports.hpp"
#include <Intro/Bases.hpp>
#include "ClientPanorama/ClientPanorama.hpp"
#include "DamageRecorder/DamageRecorder.hpp"
#include "ImGuiBinder/ImGuiBinder.hpp"
#include "ConsoleOutput/ConsoleOutput.hpp"
#include "TargetPicker/TargetPicker.hpp"
#include "TimeController/TimeController.hpp"
#include "NameController/NameController.hpp"
#include "PlayerHub/PlayerHub.hpp"
#include "FileInjector/FileInjector.hpp"
#include "SpatialProbeService/SpatialProbeService.hpp"

using tks::Framework::CreateModule;

tks::Framework::ModuleManager& CreateCS2SupportModules(tks::Framework::ModuleManager& manager) {
    manager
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
        ;
    return manager;
}