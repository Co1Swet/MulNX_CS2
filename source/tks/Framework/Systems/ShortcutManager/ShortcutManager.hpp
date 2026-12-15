#pragma once
#include <tks/Framework/Core/Module/Module.hpp>
#include <tks/Framework/Systems/InputSystem/Key/Key.hpp>

namespace tks {
    class ShortcutManager final :public tks::Module<ShortcutManager> {
        class Bind {
        public:
            std::string desc;
            std::string msg;
            tks::KeyCheckPack KCP;
        };
        std::vector<Bind>binds;

        std::unordered_map<std::string, tks::KeyCheckPack>buttons;

        void Check();
        bool Init();
    public:
        std::optional<tks::KeyCheckPack> GetButton(const std::string& name)const;
    };
}