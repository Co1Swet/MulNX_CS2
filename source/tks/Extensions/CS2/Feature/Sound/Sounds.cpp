#include "Sounds.hpp"
#include <Intro/Bases.hpp>
#include "AntiVoiceBan/AntiVoiceBan.hpp"
#include "ReShowSpeaker/ReShowSpeaker.hpp"
#include "SpeakingController/SpeakingController.hpp"
#include "HitSoundFix/HitSoundFix.hpp"
#include "SoundCircleFix/SoundCircleFix.hpp"
#include "ThrowableVoiceFix/ThrowableVoiceFix.hpp"

using tks::Framework::CreateModule;

tks::Framework::ModuleManager& CreateCS2SoundModules(tks::Framework::ModuleManager& manager) {
    manager
        | CreateModule<AntiVoiceBan>
        | CreateModule<ReShowSpeaker>
        | CreateModule<SpeakingController>
        | CreateModule<HitSoundFix>
        | CreateModule<SoundCircleFix>
        | CreateModule<ThrowableVoiceFix>
        ;
    return manager;
}
