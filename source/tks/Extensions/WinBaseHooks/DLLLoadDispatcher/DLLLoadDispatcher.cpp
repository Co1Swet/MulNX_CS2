#include "DLLLoadDispatcher.hpp"

bool DLLLoadDispatcher::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW", [](tks::Message& msg) {ins->OnModuleLoaded(msg); });

    this->hkLoadLibraryExW = tks::Hook::Create((uint8_t*)LoadLibraryExW, [](tks::Hook* hk, RegContext* ctx) {
        tks::Message msg("Hook/LoadLibraryExW"_hash);
        auto&& [lpLibFileName] = msg.Access<LPCWSTR>();
        lpLibFileName = (LPCWSTR)ctx->rcx;
        auto hFile = (HANDLE)ctx->rdx;
        auto dwFlags = *(DWORD*)&ctx->r8;
        ctx->rax = (uint64_t)hk->CallMaybeAs<decltype(&LoadLibraryExW)>(lpLibFileName, hFile, dwFlags);
        ins->PublishSync(msg);
        return tks::Hook::Then::Return;
        }) | value_or_throw;
    this->RegisterAttachHook(this->hkLoadLibraryExW, "LoadLibraryExW");

    auto pthFile = this->PathGet("Config") / "dllTargets.yaml";
    auto file= YAML::LoadFilePath(pthFile);
    for (const auto& target : file["targets"]) {
        this->targets.insert(target.as<std::string>());
        this->LogInfo(std::format("已添加拦截目标：{}", target.as<std::string>()));
    }
    return true;
}

void DLLLoadDispatcher::OnModuleLoaded(tks::Message& msg) {
    auto&& [lpLibFileName] = msg.Access<LPCWSTR>();
    fs::path fsPath(lpLibFileName);
    std::unique_lock lock(this->smutex);
    if (this->loadedModules.find(fsPath) == this->loadedModules.end()) {
        this->loadedModules.insert(fsPath);
        lock.unlock();
        this->DispatchModuleLoadMessage(fsPath);
    }
}

void DLLLoadDispatcher::DispatchModuleLoadMessage(const fs::path& modulePath) {
    auto filename = modulePath.filename().string();
    if (this->targets.find(filename) != this->targets.end()) {
        this->LogWarning(std::format("检测到目标模块加载：{}", filename));
        auto full = "Hook/LoadLibraryExW/" + filename;
        this->PublishSync(tks::HashString(full));
    }
}