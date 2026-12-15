#include "UINode.hpp"
#include <tks/Framework/Core/Core.hpp>
#include <tks/Framework/Systems/Systems.hpp>

tks::UINode tks::UINode::Create(tks::IModule* pModule) {
    tks::UINode node;
    node.hSelf = MulNXHandle::CreateHandle();
    node.HModule = pModule->GetHandle();
    return node;
}