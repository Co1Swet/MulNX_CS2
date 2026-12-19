#pragma once
#include "ModuleBase.hpp"
#include "GlobalModuleStorage.hpp"
#include <tks/Framework/Systems/Logger/LogMixin.hpp>
#include <tks/Framework/Systems/MessageManager/MsgMixin.hpp>
#include <tks/Framework/Systems/TaskSystem/TaskMixin.hpp>
#include <tks/Framework/Systems/UISystem/UIMixin.hpp>
#include <tks/Framework/Systems/PathManager/PathMixin.hpp>
#include <tks/Framework/Systems/InputSystem/InputMixin.hpp>
#include <tks/Framework/Systems/GlobalVars/GlobalVarMixin.hpp>
#include <tks/Framework/Systems/ShortcutManager/ShortcutMixin.hpp>
#include <tks/Framework/Systems/VarReflSystem/VarReflMixin.hpp>

namespace tks {
    namespace Framework{
        class Driver;
    }
    template<typename T>
    class Module :public ModuleBase, private GlobalModuleStorage<T>,
        public LogMixin<T>, public MsgMixin<T>, public TaskMixin<T>,
        public UIMixin<T>, public PathMixin<T>, public InputMixin<T>,
        public GlobalVarMixin<T>, public ShortcutMixin<T>, public VarReflMixin<T> {
    protected:
        mutable TKSRelfBool(showWindow, false);
        inline static constinit GlobalModuleStorage<T>::Accessor ins{};
    private:
        static consteval std::string_view ParseLeafName() {
            constexpr std::string_view sig = __FUNCSIG__;
            constexpr std::string_view marker = "Module<";
            auto pos = sig.find(marker);
            if (pos == std::string_view::npos) return {};
            pos += marker.size();
            int depth = 1;
            std::size_t end = pos;
            for (; end < sig.size(); ++end) {
                if (sig[end] == '<') ++depth;
                else if (sig[end] == '>') { if (--depth == 0) break; }
            }
            if (depth != 0) return {};
            std::string_view inner = sig.substr(pos, end - pos);
            for (auto kw : { "class ", "struct ", "enum ", "union " }) {
                std::string_view k{ kw };
                if (inner.starts_with(k)) { inner.remove_prefix(k.size()); break; }
            }
            if (auto lt = inner.find('<'); lt != std::string_view::npos)
                inner = inner.substr(0, lt);
            if (auto p = inner.rfind("::"); p != std::string_view::npos)
                inner.remove_prefix(p + 2);
            return inner;
        }
        inline static consteval auto GetLeafNameFixedImpl() {
            constexpr auto r = ParseLeafName();
            constexpr std::size_t N = r.size() + 1;
            FixedString<N> fs{};
            std::copy_n(r.data(), N - 1, fs.data);
            return fs;
        }
        
        inline static constexpr const auto kLeafName = GetLeafNameFixedImpl();
        inline static constexpr std::string_view kLeafNameView = kLeafName;
    public:
        inline static consteval std::string_view GetLeafName() { return kLeafNameView; }
        inline static consteval const auto& GetLeafNameFixed() { return kLeafName; }
        template<typename... Args>
        inline static GlobalModuleOwner StartLifetime(Args&&... args) {
            return GlobalModuleStorage<T>::StartLifetime(std::forward<Args>(args)...);
        }
        
        inline const char* GetName()const override { return kLeafName.c_str(); }
        inline const std::string_view& GetNameView()const override { return kLeafNameView; }

        inline static auto& GetInstance() { return *ins; }

        Module() {
            this->postInits.push_back([this]() {
                this->LogSucc("初始化成功");
                return true;
                });
            this->postDeinits.push_back([this]() {
                this->LogInfo("模块已关闭");
                return true;
                });
        }
    };

    template <typename T>
    concept IsModule = std::derived_from<T, tks::ModuleBase>;
}