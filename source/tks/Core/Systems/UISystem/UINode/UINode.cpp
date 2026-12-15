#include "UINode.hpp"
#include <tks/Core/Core/Core.hpp>
#include <tks/Core/Systems/Systems.hpp>

MulNX::UINode MulNX::UINode::Create(MulNX::IModule* pModule) {
    MulNX::UINode node;
    node.hSelf = MulNXHandle::CreateHandle();
    node.HModule = pModule->GetHandle();
    return node;
}