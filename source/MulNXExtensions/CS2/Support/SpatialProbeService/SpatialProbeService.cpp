#include "SpatialProbeService.hpp"

bool SpatialProbeService::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [this](auto&&...) {
        auto t = this->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::World::Pos_LeaCCamPathfindNodeNetwork);
        this->pCCamPathfindNodeNetwork = reinterpret_cast<CCamPathfindNodeNetwork*>(t.TryGetLeaTarget());
        this->pBuildCameraPathPointSet = (BuildCameraPathPointSet_t)this->CS2->client.GetTextRegion()
            .FindRegion(CS2::Signatures::World::Func_BuildCameraPathPointSet).Data();
        });

    return true;
}

std::vector<DirectX::XMFLOAT3> SpatialProbeService::GetPathfindNodePositions(
    const DirectX::XMFLOAT3& start, const DirectX::XMFLOAT3& end)const {
    // 这个算缓冲区，反正一直给游戏就行，只泄露这么一个对象，无所谓
    static CSCamPath path{};

    if (this->pCCamPathfindNodeNetwork->mode != 2 ||
        this->pCCamPathfindNodeNetwork->nodeCount == 0 ||
        !this->pCCamPathfindNodeNetwork->nodes) {
        
        this->LogError("CCamPathfindNodeNetwork 尚未准备完毕");
        return {};
    }
    auto r = this->pBuildCameraPathPointSet(this->pCCamPathfindNodeNetwork,
        &start, &end, &path);
    if (!r) {
        this->LogError("BuildCameraPathPointSet 失败");
        return {};
    }

    std::vector<DirectX::XMFLOAT3> copied;
    copied.reserve(path.vec.size);
    for (int i = 0; i < path.vec.size; ++i)
        copied.push_back(path.vec.elements[i]);
    return copied;
}