#pragma once
#include <tks/Framework/Systems/UISystem/UINode/UINode.hpp>

namespace tks {
    class UIPack {
        std::unordered_map<std::string, size_t>nameToIndex{};
    public:
        std::vector<tks::UINode>nodes{};
        std::pair<tks::UINode&, size_t> Push(tks::UINode&& node);
        std::optional<std::pair<std::string, std::string>>Render(const char* id);
        bool Swap(const std::string& name1, const std::string& name2);
    };
}