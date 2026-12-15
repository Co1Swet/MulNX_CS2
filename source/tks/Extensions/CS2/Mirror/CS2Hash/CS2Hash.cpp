#include "CS2Hash.hpp"

uint32_t CS2Hash::WrapHash(const std::string& str) {
    return this->CSHashString(str.c_str(), str.length(), str.length() ^ 0x31415926);
}

bool CS2Hash::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](MulNX::Message& msg) {
        auto pattern = CS2::Signatures::Utils::CSHashString;
        
        auto region = ins->CS2->client.GetTextRegion().FindRegion(pattern);
        if (!region.IsValid())MulNX::ErrorTerminate("找不到hash函数");

        ins->CSHashString = reinterpret_cast<HashFunc_t>(region.Data());

        // 使用新版哈希函数：参数为 (字符串, 长度, 种子)，返回哈希值
        ins->attacker = ins->CSHashString("attacker", 8, 0x3141592E);
        ins->userid = ins->CSHashString("userid", 6, 0x31415920);
        ins->assister = ins->CSHashString("assister", 8, 0x3141592E);
        // hitgroup 实际使用子串 "roup"，长度 4，种子 0x1717BDDE
        ins->hitgroup = ins->CSHashString("roup", 4, 0x1717BDDE);

        ins->dmg_health = ins->WrapHash("dmg_health");
        ins->health = ins->WrapHash("health");

        ins->assistedflash = ins->WrapHash("assistedflash");
        ins->headshot = ins->WrapHash("headshot");
        ins->penetrated = ins->WrapHash("penetrated");
        ins->noscope = ins->WrapHash("noscope");
        ins->thrusmoke = ins->WrapHash("thrusmoke");
        ins->attackerblind = ins->WrapHash("attackerblind");
        ins->attackerinair = ins->WrapHash("attackerinair");

        ins->weapon = ins->WrapHash("weapon");
        ins->weapon_itemid = ins->WrapHash("weapon_itemid");
        ins->weapon_fauxitemid = ins->WrapHash("weapon_fauxitemid");

        ins->LogSucc("找到CS2哈希函数并计算哈希值");
        });

    return true;
}