#include "Records.hpp"
#include <Intro/Bases.hpp>
#include "HookRecordCmd/HookRecordCmd.hpp"
#include "AdvancedRecord/AdvancedRecord.hpp"
#include "RecordFileRedirect/RecordFileRedirect.hpp"
#include "AdTimeFix/AdTimeFix.hpp"
#include "PlayProtect/PlayProtect.hpp"
#include "RecordingScheduler/RecordingScheduler.hpp"

using tks::Framework::CreateModule;

tks::Framework::ModuleManager& CreateCS2RecordModules(tks::Framework::ModuleManager& manager) {
    manager
        | CreateModule<HookRecordCmd>
        | CreateModule<RecordFileRedirect>
        | CreateModule<AdvancedRecord>
        | CreateModule<AdTimeFix>
        | CreateModule<PlayProtect>
        | CreateModule<RecordingScheduler>
        ;
    return manager;
}