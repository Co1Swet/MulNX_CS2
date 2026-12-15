#pragma once
#include <Intro/Intros.hpp>

class ConsoleOutput final :public CSModule<ConsoleOutput> {
    std::atomic<bool> enable = false;
    void ProcessMsg(tks::Message& msg);
    bool Init()override;    
};