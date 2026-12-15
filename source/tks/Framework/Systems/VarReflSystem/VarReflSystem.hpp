#pragma once
#include <tks/Framework/Core/Module/Module.hpp>

namespace tks {
    class VarReflSystem final : public Module<VarReflSystem> {
        std::unordered_map<std::string_view, size_t> nameToIndex{};
        std::vector<std::unique_ptr<IReflVar>> reflVars{};
        uint64_t successCount = 0;
        ghc::filesystem::path pthCfg{};

        bool Init()override;
        void ProcessMsg(tks::Message& msg)override;
        bool Deinit()override;

        void TrySetVarValue(const std::string& key, const std::string& value);
        void SaveVars()const;
    public:
        VarReflSystem();
        bool Register(std::unique_ptr<IReflVar> var);
    };
}