#include "ClientPanorama.hpp"

bool ClientPanorama::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](auto&&...) {
        ins->pFindHudElement = (FindHudElement_t)ins->CS2->client.GetTextRegion()
            .FindRegion(CS2::Signatures::ClientPanorama::FindHudElement).Data();
        });

    return true;
}