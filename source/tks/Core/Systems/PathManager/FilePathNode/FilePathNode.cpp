#include "../PathManager.hpp"
#include <tks/Core/Systems/Logger/Logger.hpp>

MulNX::FilePathNode* MulNX::PathManager::NodeGetFromKey(const std::string& Key) {
    auto it = this->Nodes.find(Key);
    if (it == this->Nodes.end()) {
        return nullptr;
    }
    return &it->second;
}
bool MulNX::PathManager::NodeHasRoot(FilePathNode* Node) {  
    if (!Node->Static.empty()) {
        return true;
    }
    else if (Node->KeyParent.empty()) {
        return false;
    }
    auto* nodeParent = this->NodeGetFromKey(Node->KeyParent);
    if (nodeParent == nullptr)return false;
    if (nodeParent->CurrentValue.empty())return false;
    return this->NodeHasRoot(nodeParent);
}

bool MulNX::PathManager::KeyBindParentKey(const std::string& Key, const std::string& Parent) {
    auto* Node = this->NodeGetFromKey(Key);
    if (this->NodeGetFromKey(Node->KeyParent)) {
        this->KeyUnbindParentKey(Key);
    }
    // 查找父节点
    auto* ParentNode = this->NodeGetFromKey(Parent);
    // 向父节点添加自己的信息
    ParentNode->KeySon.push_back(Key);
    // 写入新数据
    Node->KeyParent = Parent;
    Node->Static.clear();
    return true;
}
bool MulNX::PathManager::KeyUnbindParentKey(const std::string& Key) {
    auto* Node = this->NodeGetFromKey(Key);
    if (!Node->KeyParent.empty()) {
        // 查找父节点
        auto* ParentNode = this->NodeGetFromKey(Node->KeyParent);
        // 从父节点清除自己的信息
        std::erase(ParentNode->KeySon, Key);
        // 清除自身数据
        Node->KeyParent.clear();
    }
    return true;
}

bool MulNX::PathManager::CallNodeChange(FilePathNode* Node) {
    // 这里不需要加锁，内部函数只有加锁的内部函数进行访问
    if ((!this->NodeHasRoot(Node)) || Node->CurrentValue.empty()) {
        return true;
    }
    bool AllRight = true;
    if (Node->OnCurrentValueChange == nullptr) {
        AllRight = false;
    }
    else {
        AllRight = AllRight && Node->OnCurrentValueChange(this);
    }
    for (const auto& key : Node->KeySon) {
        auto it = this->Nodes.find(key);
        if (it != Nodes.end()) {
            AllRight = AllRight && this->CallNodeChange(&it->second);
        }
    }
    return AllRight;
}

void MulNX::PathManager::CreateKey(const std::string& Key, std::string&& Value, std::function<bool(PathManager*)>&& OnChange) {
    std::unique_lock lock(this->recursive_mutex);
    auto it = this->Nodes.find(Key);
    if (it != this->Nodes.end()) {
        this->LogError("key尝试被二次创建:" + Key);
        throw MulNX::Exception("key尝试被二次创建");
    }
    this->Nodes[Key] = MulNX::FilePathNode{};
    this->Nodes[Key].OnCurrentValueChange = std::move(OnChange);
    this->Nodes[Key].CurrentValue = std::move(Value);
}
bool MulNX::PathManager::KeyBindStatic(const std::string& Key, const fs::path& Position) {
    std::unique_lock lock(this->recursive_mutex);
    auto* Node = this->NodeGetFromKey(Key);
    this->KeyUnbindParentKey(Key);
    Node->Static = Position;
    if (Node->CurrentValue.empty()) {
        return true;
    }
    else {
        return this->CallNodeChange(Node);
    }
}
bool MulNX::PathManager::KeyBindDynamic(const std::string& Key, const std::string& Parent) {
    std::unique_lock lock(this->recursive_mutex);
    this->KeyBindParentKey(Key, Parent);
    // 通过Key查找当前节点
    auto* Node = this->NodeGetFromKey(Key);
    if (Node->CurrentValue.empty()) {
        return true;
    }
    else {
        return this->CallNodeChange(Node);
    }
}
bool MulNX::PathManager::KeySetCurrent(const std::string& Key, const std::string& Current) {
    std::unique_lock lock(this->recursive_mutex);
    auto* Node = this->NodeGetFromKey(Key);
    Node->CurrentValue = Current;
    bool NotCall = Node->KeyParent.empty() && Node->Static.empty();
    if (!NotCall) {
        return this->CallNodeChange(Node);
    }
    return true;
}
// ToDo 后续再处理栈溢出，反正都是我自己写的，我相信我自己
std::optional<fs::path> MulNX::PathManager::PathGetFromKey(const std::string& key) {
    std::unique_lock lock(this->recursive_mutex);
    auto* node = this->NodeGetFromKey(key);
    if (!node)return std::nullopt;
    if (!node->Static.empty()) {
        return node->Static / node->CurrentValue;
    }
    if (node->KeyParent.empty()) {
        this->LogError("一个节点在向上追溯时，发现既不存在静态绑定，父节点字符串也为空");
        return std::nullopt;
    }
    if (node->CurrentValue.empty()) {
        this->LogError(std::format("{} 对应的节点不存在当前值，无法拼接路径", key));
        return std::nullopt;
    }
    auto o = this->PathGetFromKey(node->KeyParent);
    if (!o)return std::nullopt;
    return *o / node->CurrentValue; // 一路构建完整路径
}
std::vector<std::string> MulNX::PathManager::PathFindStaticKeys(const fs::path& Target) {
    std::unique_lock lock(this->recursive_mutex);
    std::vector<std::string> result;
    // Static 均为绝对路径，相对 Target 不可能命中，短路
    if (!Target.is_absolute()) return result;
    const fs::path targetNorm = Target.lexically_normal();
    for (const auto& [key, node] : this->Nodes) {
        if (node.Static.empty()) continue;
        // CurrentValue 为空的静态节点视为"未完成"，不参与匹配（与 CallNodeChange 的约定一致）
        if (node.CurrentValue.empty()) continue;
        if ((node.Static / node.CurrentValue).lexically_normal() == targetNorm) {
            result.push_back(key);
        }
    }
    return result;
}