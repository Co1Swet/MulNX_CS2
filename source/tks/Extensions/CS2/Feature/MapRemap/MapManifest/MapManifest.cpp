#include "MapManifest.hpp"

constexpr std::string_view safeBuf = "models/tools/bullet_hit_marker.vmdl";

bool MapManifest::Init() {
    (*this)
        .SubscribeAsync("MapRemap/Set")
        ;

    // manifest 资源路径
    this->SubscribeSync("Hook/LoadLibraryExW/engine2.dll", [](auto&&...) {
        auto target = ins->CS2->engine2.GetTextRegion().FindRegion(CS2::Signatures::MapRemap::Pos_Manifest_AddFullPath).Data();
        // 表 3：完整资源路径
        ins->hkPos_Manifest_AddFullPath = tks::Hook::Create(target, [](tks::Hook* hk, RegContext* ctx) {
            auto path = (const char*)ctx->r8;
            if (!path) return tks::Hook::Then::Continue;
            std::string_view sv(path);
            std::shared_lock lock(ins->smutex);
            if (!ins->errorLoadings.contains(std::string(sv)))return tks::Hook::Then::Continue;
            ctx->r8 = std::bit_cast<uint64_t>(safeBuf.data());
            return tks::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_Manifest_AddFullPath, "Pos_Manifest_AddFullPath");
        });

    this->SubscribeSync("Hook/LoadLibraryExW/resourcesystem.dll", [](auto&&...) {
        auto textRegion = tks::Memory::DllModule(L"resourcesystem.dll").GetTextRegion();
        auto t = textRegion.FindRegion(CS2::Signatures::MapRemap::Pos_Log_Failedloading).Data();
        ins->hkPos_Log_Failedloading = tks::Hook::Create(t, [](tks::Hook* hk, RegContext* ctx) {
            auto pPath = std::bit_cast<const char*>(ctx->rax);
            auto path = std::string_view(pPath);
            if (!path.ends_with(".vmdl_c"))return tks::Hook::Then::Continue;
            path = path.substr(0, path.size() - 2);
            std::unique_lock lock(ins->smutex);
            ins->errorLoadings.insert(std::string(path));
            return tks::Hook::Then::Continue;
            }, true) | value_or_throw;
        ins->RegisterAttachHook(ins->hkPos_Log_Failedloading, "Pos_Log_Failedloading");
        });

    this->SendTask("Update", "CSControl", []() {
        ins->Update();
        return true;
        });

    return true;
}

void MapManifest::ProcessMsg(tks::Message& msg) {
    switch (msg.type) {
    case "MapRemap/Set"_hash: {
        std::unique_lock lock(this->smutex);
        this->errorLoadings.clear();
        this->LogInfo("错误拦截列表已清空");
        break;
    }
    }
}