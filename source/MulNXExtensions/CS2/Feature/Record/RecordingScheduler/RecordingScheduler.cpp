#include "RecordingScheduler.hpp"

bool RecordingScheduler::Init() {

    this->SubscribeSync("Hook/CSMainLoop", [this](auto&&...)->bool {
        this->Update();
        return true;
        });

    (*this)
        .SubscribeAsync<int>("Demo/GotoTick/Complete")
        .SubscribeAsyncEx<int, int, Steam64UID>("Record/Unit/Request")
        ;

    this->Main().Fire();

    return true;
}

void RecordingScheduler::ProcessMsg(MulNX::Message& msg) {
    switch (msg.type) {
    case "Record/Unit/Request"_hash: {
        auto&& [startTick, endTick, uid] = msg.Access<int, int, Steam64UID>();
        auto pExt = msg.asp.get<MulNX::NetExt>();
        if (!pExt) {
            this->LogError("Record/Unit/Request 消息缺少 MulNX::NetExt 附加数据");
            return;
        }
        RecordUnit unit{};
        unit.startTick = startTick;
        unit.endTick = endTick;
        unit.uid = uid;
        unit.outputDir = pExt->str1;
        unit.fileNameNoExt = pExt->str2;
        unit.campath = pExt->str3;
        this->recordQueue.push(std::move(unit));
        this->busy = true;
        break;
    }
    }
}

MulNX::CoTask RecordingScheduler::Main() {
    while (true) {
        co_await this->WaitUntil([this]() {
            return !this->recordQueue.empty();
            });
        auto unit = this->recordQueue.front();
        this->recordQueue.pop();

        auto [state, rState] = MulNX::Message::Create<MulNX::NetExt>("Record/Unit/State"_hash);
        auto&& [recordSucc] = state.Access<bool>();
        recordSucc = false;
        rState->str1 = unit.outputDir.string();
        rState->str2 = unit.fileNameNoExt;

        if (unit.campath.empty()) {
            co_await this->RecordPOVUnit(unit, recordSucc);
        }
        else {
            this->LogError("暂不支持录制campath");
        }

        this->PublishAsync(std::move(state));
        this->busy = !this->recordQueue.empty();
    }
}