#include "RoundRecordMaker.hpp"
#include <Feature/DemoSystem/RecordTaskConfiger/RecordTaskConfiger.hpp>

bool RoundRecordMaker::Init() {
    this->pConfiger = this->FindModule<RecordTaskConfiger>();

    (*this)
        .SubscribeAsyncEx<Steam64UID, size_t, size_t>("Demo/Record/Make/Kill")
        .SubscribeAsyncEx<Steam64UID, size_t>("Demo/Record/Make/RoundKill")
        .SubscribeAsyncEx<Steam64UID, size_t>("Demo/Record/Make/Death")
        .SubscribeAsyncEx<Steam64UID, size_t>("Demo/Record/Make/FullRound")
        .SubscribeAsyncEx<size_t>("Demo/Record/Make/FullRound/EveryOne")
        .SubscribeAsync<int>("Demo/Record/Commit/Round")
        ;

    this->SendTask("Update", "DemoSys", []() {
        ins->Update();
        return true;
        });

    return true;
}

void RoundRecordMaker::PublishRecordTask(Demo::Record::Task&& rTask)const {
    this->LogInfo(std::format("准备录制任务：{}", rTask.desc));
    auto [msg, rp] = MulNX::Message::Create<Demo::Record::Task>("Demo/Record/Enqueue"_hash);
    *rp = std::move(rTask);
    this->PublishAsync(std::move(msg));
}

void RoundRecordMaker::MakeFullRoundTask(const std::string& kDir, const std::string& demoName,
    Steam64UID uid, size_t round) {
    auto pDemoInfo = this->pDemSys->GetDemoInfo(kDir, demoName);
    if (!pDemoInfo)return this->LogError(std::format("无法获取Demo信息：{}{}", kDir, demoName));

    auto itPlayer = pDemoInfo->players.find(uid);
    if (itPlayer == pDemoInfo->players.end())return this->LogError(std::format("无法找到玩家：{}", uid));
    
    auto itRound = std::find_if(pDemoInfo->rounds.begin(), pDemoInfo->rounds.end(),
        [&](const Demo::Round& r) { return r.number == round; });
    if (itRound == pDemoInfo->rounds.end())return this->LogError(std::format("查找不到回合：{}", round));
        
    int startTickFull = std::max(0, itRound->freezeTimeEndTick - this->pConfiger->GetPreRoundBeginTicks());
    int endTickFull = itRound->endTick;
    const auto& player = itPlayer->second;
    if (player.roundInfo.contains(static_cast<int>(round))) {
        auto info = player.roundInfo.at(static_cast<int>(round));
        if (info.Bekilled.has_value()) {
            endTickFull = std::min(info.Bekilled->tick + 64, endTickFull);
        }
    }
    endTickFull += this->pConfiger->GetPostRoundEndTicks();

    Demo::Record::Task rTask{};
    rTask.kPath = kDir;
    rTask.demoName = demoName;
    rTask.uid = player.steamId;
    rTask.tickStart = startTickFull;
    rTask.tickEnd = endTickFull;
    rTask.roundNumber = static_cast<int>(round);
    rTask.desc = std::format("玩家 {} 第 {} 回合整段录制（{} ~ {} tick）",
        player.name, round, rTask.tickStart, rTask.tickEnd);
    rTask.fileNameNoExt = std::format("{}_{}_r{}_full", demoName, uid, round);
    this->PublishRecordTask(std::move(rTask));
}

void RoundRecordMaker::ProcessMsg(MulNX::Message& msg) {
    switch (msg.type) {
    case "Demo/Record/Commit/Round"_hash: {
        MulNX::Message commit(msg);
        commit.type = "Demo/Record/Commit/All"_hash;
        this->PublishAsync(std::move(commit));
        break;
    }
    case "Demo/Record/Make/Kill"_hash: {
        auto r= this->ParseDemoPath(msg);
        if (!r)return this->LogError(std::format("无法解析Demo路径: {}", r.error()));

        auto&& [kDir, demoName, path] = *r;
        auto&& [uid, round, idx] = msg.Access<Steam64UID, size_t, size_t>();

        auto pDemoInfo = this->pDemSys->GetDemoInfo(kDir,demoName);
        const auto& info = pDemoInfo->players.at(uid).roundInfo.at(round);
        const auto& ev = info.killEvents[idx];

        Demo::Record::Task rTask{};
        rTask.kPath = kDir;
        rTask.demoName = demoName;
        rTask.uid = ev.killerSteamId;
        rTask.type = Demo::Record::Task::Type::Normal;
        rTask.tickStart = ev.tick - this->pConfiger->GetPreRecordTicks();
        rTask.tickEnd = ev.tick + this->pConfiger->GetPostRecordTicks();
        rTask.roundNumber = static_cast<int>(round);
        rTask.roundKill = info.killEvents.size();
        rTask.killIndex = idx;
        rTask.desc = std::format("玩家 {} 击杀了 玩家 {}，录制从 {} tick到 {} tick",
            pDemoInfo->GetPlayerName(ev.killerSteamId),
            pDemoInfo->GetPlayerName(ev.victimSteamId),
            rTask.tickStart, rTask.tickEnd);
        rTask.fileNameNoExt = std::format("{}_{}_r{}_kill_{}", demoName, uid, round, idx);
        this->PublishRecordTask(std::move(rTask));
        break;
    }
    case "Demo/Record/Make/RoundKill"_hash: {
        try {
            auto r = this->ParseDemoPath(msg);
            if (!r)return this->LogError(std::format("无法解析Demo路径: {}", r.error()));

            auto&& [kDir, demoName, path] = *r;
            auto&& [uid, round] = msg.Access<Steam64UID, size_t>();

            auto pDemoInfo = this->pDemSys->GetDemoInfo(kDir, demoName);
            const auto& info = pDemoInfo->players.at(uid).roundInfo.at(round);

            for (int i = 0;i < info.killEvents.size();++i) {
                const auto& ev = info.killEvents[i];
                Demo::Record::Task rTask{};
                rTask.kPath = kDir;
                rTask.demoName = demoName;
                rTask.uid = ev.killerSteamId;
                rTask.type = Demo::Record::Task::Type::Normal;
                rTask.tickStart = ev.tick - this->pConfiger->GetPreRecordTicks();
                rTask.tickEnd = ev.tick + this->pConfiger->GetPostRecordTicks();
                rTask.roundNumber = static_cast<int>(round);
                rTask.roundKill = info.killEvents.size();
                rTask.killIndex = i;
                rTask.desc = std::format("玩家 {} 击杀了 玩家 {}，录制从 {} tick到 {} tick",
                    pDemoInfo->GetPlayerName(ev.killerSteamId),
                    pDemoInfo->GetPlayerName(ev.victimSteamId),
                    rTask.tickStart, rTask.tickEnd);
                rTask.fileNameNoExt = std::format("{}_{}_r{}_kill_{}", demoName, uid, round, i);
                this->PublishRecordTask(std::move(rTask));
            }
        }
        catch (...) {
            this->LogInfo("无有效数据，忽略一条请求");
        }
        break;
    }
    case "Demo/Record/Make/Death"_hash: {
        auto* pExt = msg.asp.get<MulNX::NetExt>();
        auto r = this->ParseDemoPath(msg);
        if (!r)return this->LogError(std::format("无法解析Demo路径: {}", r.error()));

        auto&& [kDir, demoName, path] = *r;
        auto&& [uid, round] = msg.Access<Steam64UID, size_t>();
        auto pDemoInfo = this->pDemSys->GetDemoInfo(kDir, demoName);
        const auto& info = pDemoInfo->players.at(uid).roundInfo.at(round);
        if (!info.Bekilled)return;
        auto& ev = *info.Bekilled;

        Demo::Record::Task rTask{};
        rTask.kPath = kDir;
        rTask.demoName = demoName;
        rTask.uid = ev.victimSteamId;
        rTask.tickStart = ev.tick - this->pConfiger->GetPreBekilledTicks();
        rTask.tickEnd = ev.tick + this->pConfiger->GetPostBekilledTicks();
        rTask.roundNumber = static_cast<int>(round);
        rTask.desc = std::format("玩家 {} 被 玩家 {} 击杀，录制从 {} tick到 {} tick",
            pDemoInfo->GetPlayerName(ev.victimSteamId),
            pDemoInfo->GetPlayerName(ev.killerSteamId),
            rTask.tickStart, rTask.tickEnd);
        rTask.fileNameNoExt = std::format("{}_{}_r{}_death", demoName, uid, round);
        this->PublishRecordTask(std::move(rTask));
        break;
    }
    case "Demo/Record/Make/FullRound"_hash: {
        auto r = this->ParseDemoPath(msg);
        if (!r)return this->LogError(std::format("无法解析Demo路径: {}", r.error()));

        auto&& [kDir, demoName, path] = *r;
        auto&& [uid, round] = msg.Access<Steam64UID, size_t>();
        this->MakeFullRoundTask(kDir, demoName, uid, round);
        break;
    }
    case "Demo/Record/Make/FullRound/EveryOne"_hash: {
        auto r = this->ParseDemoPath(msg);
        if (!r)return this->LogError(std::format("无法解析Demo路径: {}", r.error()));

        auto&& [kDir, demoName, path] = *r;
        auto&& [round] = msg.Access<size_t>();
        auto pDemoInfo = this->pDemSys->GetDemoInfo(kDir, demoName);
        if (!pDemoInfo) {
            this->LogError(std::format("无法获取Demo信息：{}{}", kDir, demoName));
            break;
        }
        this->LogInfo(std::format("为第 {} 回合的所有玩家准备整回合录制", round));

        for (const auto& [uid, player] : pDemoInfo->players) {
            this->MakeFullRoundTask(kDir, demoName, uid, round);
        }
        break;
    }
    }
}