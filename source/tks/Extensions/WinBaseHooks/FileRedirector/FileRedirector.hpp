#pragma once
#include <tks/Framework/Framework.hpp>
#include <tks/Utils/WinExt/HookMixin.hpp>

class IFileListenModule;

class CreateFileWControl;
class GetFileAttributesExWControl;
class CreateDirectoryWControl;

class FileRedirector final :public tks::Module<FileRedirector>, public HookMixin<FileRedirector> {
    std::unique_ptr<tks::Hook> hkCreateFileW = nullptr;
    std::unique_ptr<tks::Hook> hkGetFileAttributesExW = nullptr;
    std::unique_ptr<tks::Hook> hkCreateDirectoryW = nullptr;

    bool Init()override;

    tks::Hook::Then OnCreateFileW(CreateFileWControl* pfc, RegContext* ctx);
    tks::Hook::Then OnGetFileAttributesExW(GetFileAttributesExWControl* pac, RegContext* ctx);
    tks::Hook::Then OnCreateDirectoryW(CreateDirectoryWControl* pac, RegContext* ctx);
public:
    std::vector<IFileListenModule*> listeners;
};