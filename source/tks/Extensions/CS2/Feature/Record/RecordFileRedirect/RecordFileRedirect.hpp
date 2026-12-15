#pragma once
#include <Intro/Intros.hpp>
#include <tks/Extensions/WinBaseHooks/FileRedirector/FileListenMixin.hpp>
#include <tks/Extensions/MediaSystem/MediaModuleBase.hpp>

class RecordFileRedirect final :public CSModule<RecordFileRedirect>,
    public FileListenMixin<RecordFileRedirect>, public MediaModuleMixin<RecordFileRedirect> {
    
    fs::path dirVideos;
    std::atomic<std::shared_ptr<fs::path>> redirectBaseSnapshot{};
    bool Init()override;

    std::optional<MulNX::Hook::Then> OnCreateFileW(CreateFileWControl* pfc)override;
    std::optional<MulNX::Hook::Then> OnGetFileAttributesExW(GetFileAttributesExWControl* pac)override;
    std::optional<MulNX::Hook::Then> OnCreateDirectoryW(CreateDirectoryWControl* pdc)override;
};