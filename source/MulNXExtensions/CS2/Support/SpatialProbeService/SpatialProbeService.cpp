#include "SpatialProbeService.hpp"

bool SpatialProbeService::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [this](auto&&...) {
        
        });

    return true;
}