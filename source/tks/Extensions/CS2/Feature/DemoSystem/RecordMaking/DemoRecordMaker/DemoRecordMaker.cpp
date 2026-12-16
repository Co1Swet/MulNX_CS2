#include "DemoRecordMaker.hpp"
#include <Feature/DemoSystem/RecordTaskConfiger/RecordTaskConfiger.hpp>

bool DemoRecordMaker::Init() {
    this->pConfiger = this->FindModule<RecordTaskConfiger>();

    (*this)
        .SubscribeAsyncEx<Steam64UID>("Demo/Record/Make/FullRoundAll")
        .SubscribeAsyncEx<Steam64UID>("Demo/Record/Make/RoundKillAll")
        .SubscribeAsyncEx<Steam64UID>("Demo/Record/Make/RoundDeathAll")
        .SubscribeAsync<int>("Demo/Record/Commit/Demo")
        ;

    this->SendTask("Update", "DemoSys", []() {
        ins->Update();
        return true;
        });
    
    return true;
}

void DemoRecordMaker::ProcessMsg(tks::Message& msg) {
    switch (msg.type) {
    case "Demo/Record/Make/FullRoundAll"_hash: {
        auto r = this->ParseDemoPath(msg);
        if (!r)return this->LogError(std::format("无法解析Demo路径: {}", r.error()));
        
        auto&& [kDir, demoName, path] = *r;
        auto&& [uid] = msg.Access<Steam64UID>();
        auto pDemoInfo = this->pDemSys->GetDemoInfo(kDir, demoName);
        this->LogInfo(std::format("为玩家 {} 准备所有回合录制", pDemoInfo->players.at(uid).name));
        for (int i = pDemoInfo->rounds.front().number;i <= pDemoInfo->rounds.back().number;++i) {
            auto [one, p] = tks::Message::Create<tks::NetExt>("Demo/Record/Make/FullRound"_hash);
            p->str1 = pDemoInfo->kDir;
            p->str2 = pDemoInfo->demoFileName;
            auto&& [rUid, rRound] = one.Access<Steam64UID, size_t>();
            rUid = uid;
            rRound = i;
            this->PublishAsync(std::move(one));
        }
        break;
    }
    case "Demo/Record/Make/RoundKillAll"_hash: {
        auto r = this->ParseDemoPath(msg);
        if (!r)return this->LogError(std::format("无法解析Demo路径: {}", r.error()));
            
        auto&& [kDir, demoName, path] = *r;
        auto&& [uid] = msg.Access<Steam64UID>();
        auto pDemoInfo = this->pDemSys->GetDemoInfo(kDir, demoName);
        this->LogInfo(std::format("为玩家 {} 准备所有击杀录制", pDemoInfo->players.at(uid).name));
        for (int i = pDemoInfo->rounds.front().number;i <= pDemoInfo->rounds.back().number;++i) {
            auto [one, p] = tks::Message::Create<tks::NetExt>("Demo/Record/Make/RoundKill"_hash);
            p->str1 = pDemoInfo->kDir;
            p->str2 = pDemoInfo->demoFileName;
            auto&& [rUid, rRound] = one.Access<Steam64UID, size_t>();
            rUid = uid;
            rRound = i;
            this->PublishAsync(std::move(one));
        }
        break;
    }
    case "Demo/Record/Make/RoundDeathAll"_hash: {
        auto r = this->ParseDemoPath(msg);
        if (!r) return this->LogError(std::format("无法解析Demo路径: {}", r.error()));
            
        auto&& [kDir, demoName, path] = *r;
        auto&& [uid] = msg.Access<Steam64UID>();
        auto pDemoInfo = this->pDemSys->GetDemoInfo(kDir, demoName);
        if (!pDemoInfo) return this->LogError(std::format("无法获取Demo信息：{}{}", kDir, demoName));
            
        auto itPlayer = pDemoInfo->players.find(uid);
        if (itPlayer == pDemoInfo->players.end()) return this->LogError(std::format("无法找到玩家：{}", uid));
            
        size_t deathCount = 0;
        for (const auto& [round, info] : itPlayer->second.roundInfo) {
            if (!info.Bekilled)continue;
            auto [one, p] = tks::Message::Create<tks::NetExt>("Demo/Record/Make/Death"_hash);
            p->str1 = pDemoInfo->kDir;
            p->str2 = pDemoInfo->demoFileName;
            auto&& [rUid, rRound] = one.Access<Steam64UID, size_t>();
            rUid = uid;
            rRound = static_cast<size_t>(round);
            this->PublishAsync(std::move(one));
            ++deathCount;
        }
        this->LogInfo(std::format("为玩家 {} 准备所有死亡录制，共 {} 条", itPlayer->second.name, deathCount));
        break;
    }
    case "Demo/Record/Commit/Demo"_hash: {
        // 依赖无锁队列的特性，当所有其它任务处理投入之后，最后投入，以推动所有任务完成后一次性提交
        tks::Message flush(msg);
        flush.type = "Demo/Record/Commit/Round"_hash;
        this->PublishAsync(std::move(flush));
        break;
    }
    }
}