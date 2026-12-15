#pragma once
#include <tks/Core/Core/Module/Module.hpp>
#include <tks/Core/Systems/InputSystem/Key/Key.hpp>

namespace MulNX {
    class ShortcutManager final :public MulNX::Module<ShortcutManager> {
        class Bind {
        public:
            std::string desc;
            std::string msg;
            MulNX::KeyCheckPack KCP;
        };
        std::vector<Bind>binds;

        std::unordered_map<std::string, MulNX::KeyCheckPack>buttons;

        void Check();
        bool Init();
    public:
        std::optional<MulNX::KeyCheckPack> GetButton(const std::string& name)const;
    };
}