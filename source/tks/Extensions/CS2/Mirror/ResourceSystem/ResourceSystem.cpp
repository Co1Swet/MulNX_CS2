#include "ResourceSystem.hpp"
#include <tks/ThirdParty/cs2_dumper/interfaces.hpp>
#include <CS2Math/MurmurHash/MurmurHash.hpp>

bool ResourceSystem::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/resourcesystem.dll", [](tks::Message& msg) {
        ins->OnResourceSystem();
        });

    return true;
}

void ResourceSystem::OnResourceSystem() {
    this->resourcesystem = tks::Memory::DllModule(L"resourcesystem.dll");
    this->pGameResourcesystem = (void*)(this->resourcesystem.GetBaseAddress() +
        cs2_dumper::interfaces::resourcesystem_dll::ResourceSystem013);
    if (!this->pGameResourcesystem)tks::ErrorTerminate("找不到游戏资源系统");
    this->LogSucc("查找到游戏资源系统");

    ins->pFindByHash = (FindResourceByHash_t)this->resourcesystem.GetTextRegion().
        FindRegion(CS2::Signatures::ResourceSystem::Func_FindResourceByHash).Data();
}

void ResourceSystem::GetMaterials(uint64_t magic, GetMaterialsArrayResult* out, uint8_t unk) {
    using GetMaterials_t = void(*)(void* This, uint64_t magic, GetMaterialsArrayResult* out, uint8_t unk);
    auto pGetMaterials_t = (GetMaterials_t)IVClass::Assume(this->pGameResourcesystem)->GetVFuncPtr(32);
    return pGetMaterials_t(this->pGameResourcesystem, magic, out, unk);
}
CS2::CResourceBinding* ResourceSystem::PreCache(CBufferStringResource* path, const char* name) {
    using PreCacheFn_t = CS2::CResourceBinding* (*)(void* pThis, CBufferStringResource* path, const char* name);
    auto pPreCache = (PreCacheFn_t)IVClass::Assume(this->pGameResourcesystem)->GetVFuncPtr(40);
    return pPreCache(this->pGameResourcesystem, path, name);
}
CS2::CResourceBinding* ResourceSystem::PreCache(const char* path) {
    CBufferStringResource wrapper{ path };
    wrapper.buf.FixupPathName(0x5C); // back slash
    wrapper.buf.ToLowerFast(0);
    wrapper.buf.FixSlashes(0x2F); // forward slash

    CS2::CBufferString extension;
    extension.ExtractFileExtension(wrapper.buf.c_str());

    auto hash = CS2::MurmurHash64B(wrapper.buf.c_str(), wrapper.buf.Length(), 0xEDABCDEF);

    auto pWrapper = (unsigned char*)&wrapper;
    memcpy(pWrapper + 0xD0, &hash, 8);
    memcpy(pWrapper + 0xD8, extension.c_str(), 8);

    return this->PreCache(&wrapper, "");
}
bool ResourceSystem::IsResourceReachable(uint64_t hash) {
    uint64_t node = ins->pFindByHash((uint64_t)this->pGameResourcesystem + 2808 * 4, hash);
    return node != 0;
}
bool ResourceSystem::IsResourceReachable(const char* path) {
    CBufferStringResource wrapper{ path };
    wrapper.buf.FixupPathName(0x5C); // back slash
    wrapper.buf.ToLowerFast(0);
    wrapper.buf.FixSlashes(0x2F); // forward slash

    CS2::CBufferString extension;
    extension.ExtractFileExtension(wrapper.buf.c_str());

    auto hash = CS2::MurmurHash64B(wrapper.buf.c_str(), wrapper.buf.Length(), 0xEDABCDEF);
    return this->IsResourceReachable(hash);
}