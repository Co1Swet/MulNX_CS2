#include "CSDemoController.hpp"
#include <Intro/HookConsole/HookConsole.hpp>
#include <Support/TimeController/TimeController.hpp>

bool CSDemoController::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](auto&&...) {
        ins->pGetCCSDemoController = (GetCCSDemoController_t)ins->CS2->client.GetTextRegion()
            .FindRegion(CS2::Signatures::Demo::Pos_Call_GetCCSDemoController).TryGetCallTarget();
        if (!ins->pGetCCSDemoController)tks::ErrorTerminate("找不到 pGetCCSDemoController");
        });

    this->SubscribeSync("Hook/CSMainLoop", [](auto&&...) {
        try {
            ins->UpdateRound();
            ins->Update();
        }
        catch (const tks::Exception& e) {
            ins->LogError(e);
        }
        });

    (*this)
        .SubscribeAsync<void>("Demo/PrevRound")
        .SubscribeAsync<void>("Demo/NextRound")
        .SubscribeAsync<int>("Demo/GotoRound")
        ;

    return true;
}

void CSDemoController::ProcessMsg(tks::Message& msg) {
    switch (msg.type) {
    case "Demo/PrevRound"_hash: {
        const int round = this->currentRound.load(std::memory_order_acquire);
        this->GotoRound(round - 1);
        break;
    }
    case "Demo/NextRound"_hash: {
        const int round = this->currentRound.load(std::memory_order_acquire);
        this->GotoRound(round + 1);
        break;
    }
    case "Demo/GotoRound"_hash: {
        auto&& [round] = msg.Access<int>();
        this->GotoRound(round);
        break;
    }
    }
}

void CSDemoController::UpdateRound() {
    auto* pCtrler = this->pGetCCSDemoController();

    const auto count = tks::MRead(&pCtrler->m_nRoundCount);
    this->totalRounds.store(count, std::memory_order_release);
    auto* pRounds = tks::MRead(&pCtrler->m_pRoundIntervals);
    if (count == 0 || !pRounds)return;

    const int currentTick = this->CS2Time->GetDemoTick();

    for (size_t i = 0; i < count; ++i) {
        const int start = tks::MRead(&pRounds[i].nTickStart);
        const int end = tks::MRead(&pRounds[i].nTickEnd);
        if (currentTick >= start && currentTick < end) {
            this->currentRound.store(static_cast<int>(i) + 1, std::memory_order_release);
            return;
        }
    }
    this->currentRound.store(0, std::memory_order_release);
}

void CSDemoController::GotoRound(int round) {
    auto* pCtrler = this->pGetCCSDemoController();

    const auto count = tks::MRead(&pCtrler->m_nRoundCount);
    auto* pRounds = tks::MRead(&pCtrler->m_pRoundIntervals);
    if (count == 0 || !pRounds) return;

    const int idx = round - 1;
    if (idx < 0) {
        this->AsyncCommand("demo_gototick 0");
    }
    else if (idx >= static_cast<int>(count)) {
        const int targetTick = tks::MRead(&pRounds[0].nTickStart);
        this->AsyncCommand(std::format("demo_gototick {}", targetTick));
    }
    else {
        const int targetTick = tks::MRead(&pRounds[idx].nTickStart);
        this->AsyncCommand(std::format("demo_gototick {}", targetTick));
    }
}