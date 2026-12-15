#include "Demos.hpp"
#include <Intro/Bases.hpp>
#include "DemLoading/DemoFiles/DemoFiles.hpp"
#include "DemLoading/DemoJSONReader/DemoJSONReader.hpp"
#include "DemLoading/DemoAnalyzer/DemoAnalyzer.hpp"
#include "RecordTaskConfiger/RecordTaskConfiger.hpp"
#include "DemoRecorder/DemoRecorder.hpp"
#include "RecordMakeUI/RecordTaskMaker/RecordTaskMaker.hpp"
#include "RecordMakeUI/DemEasyView/DemEasyView.hpp"
#include "DemUI/DemoEventsRender/DemoEventsRender.hpp"
#include "DemUI/DemoPlayerInfoRender/DemoPlayerInfoRender.hpp"
#include "DemRecordPassManager/DemRecordPassManager.hpp"
#include "RecordMaking/RoundRecordMaker/RoundRecordMaker.hpp"
#include "RecordMaking/DemoRecordMaker/DemoRecordMaker.hpp"
#include "RecordMaking/AutoRecordRule/AutoRecordRule.hpp"
#include "RecordMaking/PassRecordMaker/PassRecordMaker.hpp"

using tks::Framework::CreateModule;

tks::Framework::ModuleManager& CreateCS2DemoModules(tks::Framework::ModuleManager& manager) {
    manager
        | CreateModule<DemoSystem>
        | CreateModule<DemoFiles>
        | CreateModule<DemoAnalyzer>
        | CreateModule<DemoJSONReader>
        | CreateModule<DemEasyView>
        | CreateModule<RoundRecordMaker>
        | CreateModule<DemoRecordMaker>
        | CreateModule<AutoRecordRule>
        | CreateModule<PassRecordMaker>
        | CreateModule<RecordTaskConfiger>
        | CreateModule<RecordTaskMaker>
        | CreateModule<DemRecordPassManager>
        | CreateModule<DemSortPass>
        | CreateModule<DemMergePass>
        | CreateModule<DemoRecorder>
        | CreateModule<DemoEventsRender>
        | CreateModule<DemoPlayerInfoRender>
        ;
    return manager;
}