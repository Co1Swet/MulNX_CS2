add_library(CS2Record STATIC
    HookRecordCmd/HookRecordCmd.cpp
    AdvancedRecord/AdvancedRecord.cpp
    RecordFileRedirect/RecordFileRedirect.cpp
    AdTimeFix/AdTimeFix.cpp
    PlayProtect/PlayProtect.cpp
    RecordingScheduler/RecordingScheduler.cpp
    RecordingScheduler/RecordPOVUnit.cpp
    RecordingScheduler/RecordBaseUint.cpp
    Records.cpp
)
target_link_libraries(CS2Record PUBLIC
    CS2Support
)