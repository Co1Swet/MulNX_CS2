#include "ResponseSystemMgr.hpp"

bool ResponseSystemMgr::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/server.dll", [&](auto&&...) {
        auto server = MulNX::Memory::DllModule(L"server.dll");
        CS2::CResponseCriteriaSet::pCtor = (CS2::CResponseCriteriaSet::Ctor_t)server.GetTextRegion()
            .FindRegion(CS2::Signatures::Econ::CResponseCriteriaSet::Ctor).Data();
        CS2::CResponseCriteriaSet::pDtor = (CS2::CResponseCriteriaSet::Dtor_t)server.GetTextRegion()
            .FindRegion(CS2::Signatures::Econ::CResponseCriteriaSet::Dtor).Data();
        CS2::CResponseCriteriaSet::pSetStr = (CS2::CResponseCriteriaSet::SetStr_t)server.GetTextRegion()
            .FindRegion(CS2::Signatures::Econ::CResponseCriteriaSet::SetStr).Data();

        CS2::CResponseQueryResult::pCtor = (CS2::CResponseQueryResult::Ctor_t)server.GetTextRegion()
            .FindRegion(CS2::Signatures::Econ::CResponseQueryResult::Ctor).Data();
        CS2::CResponseQueryResult::pDtor = (CS2::CResponseQueryResult::Dtor_t)server.GetTextRegion()
            .FindRegion(CS2::Signatures::Econ::CResponseQueryResult::Dtor).Data();
        });

    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [this](auto&&...) {
        this->ppResponseSystemManager = (CS2::CResponseSystemManager**)this->CS2->client.GetTextRegion()
            .FindRegion(CS2::Signatures::Econ::Pos_GetResponseSystemManager).TryGetMovRipTarget();
        });

    return true;
}
CS2::ResponseSystem* ResponseSystemMgr::GetResponseSystem() {
    auto pResponseSystemManager = *this->ppResponseSystemManager;
    return pResponseSystemManager->GetResponseSystem();
}