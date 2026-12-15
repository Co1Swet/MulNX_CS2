#pragma once
#include <Intro/Intros.hpp>

class NameController final :public CSModule<NameController> {
    std::array<char[128], 64>nameReplace{};
    std::map<uint64_t, int>nameReplaceInfo{};
    MulReflBool(noClantag, false);

    std::unique_ptr<tks::Hook>hkGetDecoratedPlayerName = nullptr;
    std::unique_ptr<tks::Hook>hkGetPlayerName = nullptr;

    std::string newNameBuffer;
    bool Init()override;
    void ProcessMsg(tks::Message& Msg)override;
    void UIPlayer(tks::Message* msg);

    bool SetReplace(Steam64UID uid, const std::string& newName);

    tks::Hook::Then HandleGetDecoratedPlayerName(tks::Hook* hk, RegContext* ctx);
};