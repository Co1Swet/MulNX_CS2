#pragma once
#include <Feature/DemoSystem/DemoSystem.hpp>

class DemoRecordMaker final :public DemModule<DemoRecordMaker> {
    class RecordTaskConfiger* pConfiger = nullptr;

    bool Init()override;
    void ProcessMsg(tks::Message& msg)override;
};