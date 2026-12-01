#pragma once
#include <Intro/Intros.hpp>

class SpatialProbeService final :public CSModule<SpatialProbeService> {
    struct CCamPathfindNodeNetwork {
        uint32_t mode;
        uint32_t unk04;
        uint32_t nodeCount;  // +0x08
        uint32_t unk0C;
        void* nodes;      // +0x10，stride 40
    };
    static_assert(offsetof(CCamPathfindNodeNetwork, nodes) == 0x10);
    CCamPathfindNodeNetwork* pCCamPathfindNodeNetwork = nullptr;

    struct CUtlVectorFloat3 {
        int size = 0;         // +0x00
        std::byte pad[0x04];
        DirectX::XMFLOAT3* elements = nullptr;
        unsigned int max_capacity = 0;         // +0x10
        int flags = 0;         // +0x14  0=几何增长；高两位=外部buffer
    };
    static_assert(sizeof(CUtlVectorFloat3) == 0x18);

    struct CSCamPath {
        CUtlVectorFloat3 vec;       // +0x00..+0x17  (24B)
        std::uint64_t derived[2]{}; // +0x18..+0x27  (16B，构造时清零)
        float cachedLength = -1.0f; // +0x28
        // sizeof 对齐到 0x30，字段有效到 0x2C
    };
    using BuildCameraPathPointSet_t = bool(*)(CCamPathfindNodeNetwork* net,
        const DirectX::XMFLOAT3* start, const DirectX::XMFLOAT3* end, CSCamPath* pVec);
    BuildCameraPathPointSet_t pBuildCameraPathPointSet = nullptr;

    bool Init()override;
public:
    std::vector<DirectX::XMFLOAT3> GetPathfindNodePositions(
        const DirectX::XMFLOAT3& start, const DirectX::XMFLOAT3& end)const;
};