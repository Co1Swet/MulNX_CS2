#include "CampathManager.hpp"
#include <Intro/HookView/HookView.hpp>
#include <algorithm>
#include <cmath>

void CampathManager::ProcessModifyMsg(MulNX::Message& msg) {
    switch (msg.type) {
    case "Campath/AddKeyframe"_hash: {
        auto& name = msg.asp.get<MulNX::NetExt>()->str1;
        std::unique_lock lock(this->smutex);
        auto pCampath = this->FindCampath(name);
        if (!pCampath)break;
        auto&& [t, x, y, z, fov, rx, ry, rz, d1, d2, d3, d4] =
            msg.Access<float, float, float, float, float, float, float, float, float, float, float, float>();
        MulNX::Math::View view{};
        view.position = { x,y,z };
        view.rotation = { rx,ry,rz };
        view.FOV = fov;
        view.dof.NearBlurry = d1;
        view.dof.NearCrisp = d2;
        view.dof.FarCrisp = d3;
        view.dof.FarBlurry = d4;
        MulNX::Math::CameraKeyframe keyframe{};
        keyframe.PositionAndFOV = view.ToPositionAndFOV();
        keyframe.RotationQuat = view.ToRotationQuat();
        keyframe.dof = view.ToDOFPack();
        keyframe.time = t;
        pCampath->AddKeyframe(std::move(keyframe));
        break;
    }
    case "Campath/DeleteKeyframe"_hash: {
        auto& name = msg.asp.get<MulNX::NetExt>()->str1;
        std::unique_lock lock(this->smutex);
        auto pCampath = this->FindCampath(name);
        if (!pCampath)break;
        auto&& [index] = msg.Access<size_t>();
        auto res = pCampath->TryDeleteKeyframe(index);
        if (!res.has_value()) {
            return this->LogError(std::format("删除关键帧失败：{}，索引：{}，错误信息：{}", name, index, res.error()));
        }
        this->LogSucc(std::format("成功删除关键帧：{}，索引：{}", name, index));
        break;
    }
    case "Campath/CopyKeyframe"_hash: {
        auto& name = msg.asp.get<MulNX::NetExt>()->str1;
        std::unique_lock lock(this->smutex);
        auto pCampath = this->FindCampath(name);
        if (!pCampath)break;
        auto&& [index] = msg.Access<size_t>();
        pCampath->AddKeyframe(pCampath->GetKeyFrame(index));
        break;
    }
    case "Campath/ClearOne"_hash: {
        auto& name = msg.asp.get<MulNX::NetExt>()->str1;
        std::unique_lock lock(this->smutex);
        auto pCampath = this->FindCampath(name);
        if (!pCampath)break;
        pCampath->Clear();
        break;
    }
    case "Campath/GeneratePath"_hash: {
        auto& name = msg.asp.get<MulNX::NetExt>()->str1;
        this->CampathGeneratePath(name);
        break;
    }
    }
}

void CampathManager::CampathGeneratePath(const std::string& name) {
    std::unique_lock lock(this->smutex);
    auto pCampath = this->FindCampath(name);
    if (!pCampath)return;

    const auto& keyframes = pCampath->GetKeyframes();
    if (keyframes.size() < 2) {
        this->LogError("至少需要两个关键帧才能生成运镜轨迹");
        return;
    }

    const auto startFrame = keyframes.front();
    const auto endFrame = keyframes.back();
    const auto startPosition = startFrame.GetPosition();
    const auto endPosition = endFrame.GetPosition();
    auto pathPositions = this->pSpatialProbeService->GetPathfindNodePositions(
        startPosition, endPosition);
    if (pathPositions.empty())return;

    auto distanceSquared = [](const DirectX::XMFLOAT3& a, const DirectX::XMFLOAT3& b) {
        const float x = a.x - b.x;
        const float y = a.y - b.y;
        const float z = a.z - b.z;
        return x * x + y * y + z * z;
    };
    std::vector<DirectX::XMFLOAT3> positions;
    positions.reserve(pathPositions.size() + 2);
    positions.push_back(startPosition);
    for (const auto& position : pathPositions) {
        if (distanceSquared(positions.back(), position) > 0.0001f)
            positions.push_back(position);
    }
    if (distanceSquared(positions.back(), endPosition) > 0.0001f)
        positions.push_back(endPosition);
    if (positions.size() < 2) {
        this->LogError("寻路结果没有形成有效的运镜轨迹");
        return;
    }

    const double startTime = startFrame.time;
    const double duration = endFrame.time - startTime;
    if (duration <= 0.0) {
        this->LogError("首尾关键帧时间相同，无法生成有时长的运镜轨迹");
        return;
    }

    this->CampathGenerateKeyframes(*pCampath, startFrame, endFrame, positions);
}

void CampathManager::CampathGenerateKeyframes(FreeCameraPath& campath,
    const MulNX::Math::CameraKeyframe& startFrame,
    const MulNX::Math::CameraKeyframe& endFrame,
    const std::vector<DirectX::XMFLOAT3>& positions) {

    using DirectX::XMFLOAT3;
    using DirectX::XMVECTOR;

    // =========================================================
    // 常量区
    // =========================================================
    // 位置生成
    constexpr double dsSample = 20.0;  // 重采样间距
    constexpr double epsDup = 1.0;   // 去重阈值
    constexpr float  maxProbeDist = 60.0f; // 侧向最大探测距离
    constexpr float  targetDist = 50.0f; // 期望离墙距离
    constexpr int    rayIter = 6;     // 射线二分次数
    constexpr int    smoothIter = 15;    // 横向偏移量平滑次数

    // 朝向（引力源模型）
    constexpr double lookaheadFrac = 0.05;
    constexpr double lookaheadMin = 50.0;
    constexpr double lookaheadMax = 300.0;
    constexpr float  baseWeight = 2.5f;

    constexpr double anchorDistFrac = 1.5;
    constexpr double anchorDistMax = 1000.0;
    constexpr double anchorDistAdd = 200.0;
    constexpr float  anchorWeight = 4.0f;
    constexpr double anchorSigma = 0.05;
    constexpr int    smoothWin = 3;

    // =========================================================
    // 入口检查
    // =========================================================
    if (positions.size() < 2) { this->LogError("有效路径点不足"); return; }
    const double startTime = startFrame.time;
    const double duration = endFrame.time - startTime;
    if (duration <= 0.0) { this->LogError("首尾关键帧时间相同"); return; }
    const XMVECTOR startDOF = startFrame.dof;
    const XMVECTOR endDOF = endFrame.dof;

    // =========================================================
    // 几何工具
    // =========================================================
    auto sub3 = [](const XMFLOAT3& a, const XMFLOAT3& b) -> XMFLOAT3 { return { a.x - b.x, a.y - b.y, a.z - b.z }; };
    auto add3 = [](const XMFLOAT3& a, const XMFLOAT3& b) -> XMFLOAT3 { return { a.x + b.x, a.y + b.y, a.z + b.z }; };
    auto mul3 = [](const XMFLOAT3& a, float s) -> XMFLOAT3 { return { a.x * s, a.y * s, a.z * s }; };
    auto len3 = [](const XMFLOAT3& a) -> float { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); };
    auto dist3 = [&](const XMFLOAT3& a, const XMFLOAT3& b) -> float { return len3(sub3(a, b)); };
    auto norm3 = [&](const XMFLOAT3& a) -> XMFLOAT3 {
        float l = len3(a); if (l < 1e-6f) return { 0, 0, 0 };
        return { a.x / l, a.y / l, a.z / l }; };
    auto lerp3 = [](const XMFLOAT3& a, const XMFLOAT3& b, double t) -> XMFLOAT3 {
        return { (float)(a.x + (b.x - a.x) * t), (float)(a.y + (b.y - a.y) * t), (float)(a.z + (b.z - a.z) * t) }; };

    // =========================================================
    // 可见性预言机
    // =========================================================
    auto segmentFree = [&](const XMFLOAT3& a, const XMFLOAT3& b) -> bool {
        if (dist3(a, b) < 0.1f) return true;
        auto path = this->pSpatialProbeService->GetPathfindNodePositions(a, b);
        return !path.empty() && path.size() == 2;
        };

    // =========================================================
    // Phase 1: 去重 + 等弧长重采样
    // =========================================================
    std::vector<XMFLOAT3> dedup;
    dedup.push_back(positions.front());
    for (size_t i = 1; i < positions.size(); ++i)
        if (dist3(dedup.back(), positions[i]) > (float)epsDup)
            dedup.push_back(positions[i]);
    if (dedup.size() < 2) { this->LogError("去重后点不足"); return; }

    std::vector<double> cum(dedup.size(), 0.0);
    for (size_t i = 1; i < dedup.size(); ++i)
        cum[i] = cum[i - 1] + dist3(dedup[i - 1], dedup[i]);
    const double totalLen = cum.back();
    if (totalLen <= 1e-6) return;

    const int N = (int)std::clamp(std::ceil(totalLen / dsSample), 4.0, 1024.0);
    std::vector<XMFLOAT3> P(N + 1);
    {
        size_t seg = 1;
        for (int i = 0; i <= N; ++i) {
            double s = totalLen * i / N;
            while (seg < dedup.size() - 1 && cum[seg] < s) ++seg;
            double segLen = cum[seg] - cum[seg - 1];
            double t = segLen > 1e-9 ? (s - cum[seg - 1]) / segLen : 0.0;
            P[i] = lerp3(dedup[seg - 1], dedup[seg], std::clamp(t, 0.0, 1.0));
        }
    }
    P.front() = dedup.front();
    P.back() = dedup.back();

    // =========================================================
    // Phase 2: 二维侧向法线计算 (严格遵循 X前、Y左、Z上)
    // =========================================================
    std::vector<XMFLOAT3> normals(N + 1);
    for (int k = 0; k <= N; ++k) {
        XMFLOAT3 tangent{ 1, 0, 0 };
        if (k == 0)       tangent = norm3(sub3(P[1], P[0]));
        else if (k == N)  tangent = norm3(sub3(P[N], P[N - 1]));
        else              tangent = norm3(sub3(P[k + 1], P[k - 1]));

        tangent.z = 0.0f;
        if (len3(tangent) < 1e-4f) tangent = { 1, 0, 0 };
        else tangent = norm3(tangent);

        // Z_axis (0,0,1) × (x,y,0) = (-y, x, 0)
        normals[k] = { -tangent.y, tangent.x, 0.0f };
    }

    // =========================================================
    // Phase 3: 双侧射线探测找可用空间，计算一维横向偏移量
    // =========================================================
    std::vector<float> offset(N + 1, 0.0f);

    auto getMaxFreeDist = [&](const XMFLOAT3& origin, const XMFLOAT3& dir) -> float {
        float lo = 0.0f, hi = maxProbeDist;
        if (segmentFree(origin, add3(origin, mul3(dir, hi)))) return hi;
        for (int i = 0; i < rayIter; ++i) {
            float mid = 0.5f * (lo + hi);
            if (segmentFree(origin, add3(origin, mul3(dir, mid)))) lo = mid;
            else hi = mid;
        }
        return lo;
        };

    for (int k = 1; k < N; ++k) {
        XMFLOAT3 nL = normals[k];
        XMFLOAT3 nR = mul3(nL, -1.0f);
        float dL = getMaxFreeDist(P[k], nL);
        float dR = getMaxFreeDist(P[k], nR);

        if (dL < targetDist && dR < targetDist) continue;

        if (dL > dR) {
            offset[k] = std::clamp(dL - targetDist, 0.0f, maxProbeDist * 0.5f);
        }
        else {
            offset[k] = -std::clamp(dR - targetDist, 0.0f, maxProbeDist * 0.5f);
        }
    }
    offset.front() = 0.0f;
    offset.back() = 0.0f;

    // =========================================================
    // Phase 4: 一维偏移量平滑 + 连通性兜底校验
    // =========================================================
    for (int iter = 0; iter < smoothIter; ++iter) {
        std::vector<float> next = offset;
        for (int k = 1; k < N; ++k)
            next[k] = 0.25f * offset[k - 1] + 0.5f * offset[k] + 0.25f * offset[k + 1];
        offset.swap(next);
    }

    std::vector<XMFLOAT3> finalPts(N + 1);
    for (int k = 0; k <= N; ++k)
        finalPts[k] = add3(P[k], mul3(normals[k], offset[k]));

    // 兜底校验
    for (int pass = 0; pass < 10; ++pass) {
        bool fixed = false;
        for (int k = 0; k < N; ++k) {
            if (!segmentFree(finalPts[k], finalPts[k + 1])) {
                offset[k] *= 0.5f;
                offset[k + 1] *= 0.5f;
                finalPts[k] = add3(P[k], mul3(normals[k], offset[k]));
                finalPts[k + 1] = add3(P[k + 1], mul3(normals[k + 1], offset[k + 1]));
                fixed = true;
            }
        }
        if (!fixed) break;
    }

    // =========================================================
    // Phase 5: 弧长计算
    // =========================================================
    std::vector<double> arc(N + 1, 0.0);
    for (int k = 1; k <= N; ++k) arc[k] = arc[k - 1] + dist3(finalPts[k - 1], finalPts[k]);
    const double totalArc = arc.back();
    if (totalArc <= 1e-6) { this->LogError("优化后路径无效"); return; }

    // =========================================================
    // Phase 6: 朝向规划 (引力源模型)
    // =========================================================
    const double lookaheadDist = std::clamp(totalArc * lookaheadFrac, lookaheadMin, lookaheadMax);
    auto lookaheadAt = [&](int k) -> XMFLOAT3 {
        double target = arc[k] + lookaheadDist;
        if (target >= totalArc) return finalPts.back();
        int j = (int)(std::lower_bound(arc.begin(), arc.end(), target) - arc.begin());
        if (j <= 0) j = 1;
        if (j > N)  j = N;
        double segLen = arc[j] - arc[j - 1];
        double r = segLen > 1e-9 ? (target - arc[j - 1]) / segLen : 0.0;
        return lerp3(finalPts[j - 1], finalPts[j], std::clamp(r, 0.0, 1.0));
        };

    // 1. 计算首尾朝向投射出的锚点
    struct AnchorSrc { XMFLOAT3 pos; double center; double sigma; float weight; };
    std::vector<AnchorSrc> anchors;
    {
        XMFLOAT3 fs{}, fe{};
        // CS2 中 X 轴向前
        XMVECTOR forwardVec = DirectX::XMVectorSet(1, 0, 0, 0);
        DirectX::XMStoreFloat3(&fs, DirectX::XMVector3Rotate(forwardVec, startFrame.RotationQuat));
        DirectX::XMStoreFloat3(&fe, DirectX::XMVector3Rotate(forwardVec, endFrame.RotationQuat));

        double anchorDist = std::min(anchorDistMax, totalArc * anchorDistFrac + anchorDistAdd);
        anchors.push_back({ add3(finalPts.front(), mul3(fs, (float)anchorDist)), 0.0, anchorSigma, anchorWeight });
        anchors.push_back({ add3(finalPts.back(), mul3(fe, (float)anchorDist)), 1.0, anchorSigma, anchorWeight });
    }

    // 2. 混合引力源：基准前瞻点 + 首尾锚点（高斯权重）
    std::vector<XMFLOAT3> pLook(N + 1);
    for (int k = 0; k <= N; ++k) {
        const XMFLOAT3& P = finalPts[k];
        const double u_s = arc[k] / totalArc;
        XMFLOAT3 accum = mul3(lookaheadAt(k), baseWeight);
        double wTotal = baseWeight;

        for (const auto& a : anchors) {
            double du = (u_s - a.center) / std::max(a.sigma, 1e-6);
            double wT = std::exp(-du * du);
            if (wT < 0.01) continue;
            accum = add3(accum, mul3(a.pos, (float)wT * a.weight));
            wTotal += wT * a.weight;
        }
        pLook[k] = mul3(accum, (float)(1.0 / std::max(wTotal, 1e-6)));
    }

    // 3. 滑动窗口平滑引力源轨迹
    std::vector<XMFLOAT3> pLookSmooth(N + 1);
    int half = smoothWin / 2;
    for (int k = 0; k <= N; ++k) {
        XMFLOAT3 sum{ 0, 0, 0 }; int cnt = 0;
        for (int d = -half; d <= half; ++d) {
            int j = k + d;
            if (j < 0 || j > N) continue;
            sum = add3(sum, pLook[j]); ++cnt;
        }
        pLookSmooth[k] = mul3(sum, 1.0f / std::max(cnt, 1));
    }

    // 4. 转换为四元数（包含半球对齐）
    std::vector<XMVECTOR> quats(N + 1);
    XMVECTOR prevQ = startFrame.RotationQuat;
    for (int k = 0; k <= N; ++k) {
        XMFLOAT3 dir = sub3(pLookSmooth[k], finalPts[k]);
        float dl = len3(dir);
        if (dl < 1e-3f) {
            dir = (k < N) ? sub3(finalPts[k + 1], finalPts[k]) : sub3(finalPts[k], finalPts[k - 1]);
            dir = len3(dir) < 1e-3f ? XMFLOAT3{ 1, 0, 0 } : norm3(dir);
        }
        else dir = mul3(dir, 1.0f / dl);

        XMFLOAT3 euler{};
        MulNX::Math::CSDirToEuler(dir, euler);
        euler.z = 0.0f;
        XMVECTOR q = DirectX::XMQuaternionNormalize(MulNX::Math::CSEulerToQuatVec(euler));
        if (k > 0) {
            float dot = DirectX::XMVectorGetX(DirectX::XMQuaternionDot(prevQ, q));
            if (dot < 0.0f) q = DirectX::XMVectorNegate(q);
        }
        prevQ = q;
        quats[k] = q;
    }

    // =========================================================
    // Phase 7: 写入关键帧
    // =========================================================
    std::vector<MulNX::Math::CameraKeyframe> generated;
    generated.reserve(N + 1);
    const float startFOV = startFrame.GetFOV();
    const float endFOV = endFrame.GetFOV();
    for (int k = 0; k <= N; ++k) {
        const float arcRatio = (float)(arc[k] / totalArc);
        MulNX::Math::CameraKeyframe kf{};
        kf.PositionAndFOV = DirectX::XMVectorSet(
            finalPts[k].x, finalPts[k].y, finalPts[k].z,
            startFOV + (endFOV - startFOV) * arcRatio);
        kf.RotationQuat = quats[k];
        kf.dof = DirectX::XMVectorLerp(startDOF, endDOF, arcRatio);
        kf.time = startTime + duration * arcRatio;
        generated.push_back(std::move(kf));
    }

    campath.Clear();
    for (const auto& kf : generated) campath.AddKeyframe(kf);

    this->LogSucc(std::format(
        "运镜轨迹：{}，输入点：{}，重采样：{}，最终关键帧：{}",
        campath.GetName(), positions.size(), N + 1, generated.size()));
}