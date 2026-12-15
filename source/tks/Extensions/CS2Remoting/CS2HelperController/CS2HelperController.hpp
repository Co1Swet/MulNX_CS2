#pragma once
#include <tks/Framework/Framework.hpp>
#include <tks/Framework/Base/fs.hpp>

class CS2HelperController final :public tks::Module<CS2HelperController> {
    class DLLInjectHelper* pInjectHelper = nullptr;
    fs::path CS2OBToolPath;
    fs::path dirTools;
    fs::path dirFFmpeg;
    std::vector<std::string> ffmpegsDll{};
    MulReflBool(injectReshade, true);
    bool Init()override;
    void DoInject(PROCESS_INFORMATION& pi, const fs::path& dllPath);
public:
    bool Remoting(PROCESS_INFORMATION& pi);
};