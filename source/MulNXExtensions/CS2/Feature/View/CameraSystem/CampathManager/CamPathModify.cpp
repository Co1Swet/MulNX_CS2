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

// 文件顶部确保有：
// #include <functional>
// #include <algorithm>
// #include <cmath>

void CampathManager::CampathGenerateKeyframes(FreeCameraPath& campath,
    const MulNX::Math::CameraKeyframe& startFrame,
    const MulNX::Math::CameraKeyframe& endFrame,
    const std::vector<DirectX::XMFLOAT3>& positions) {

    // ================================================================
    // 所有可调参数
    // ================================================================

    // ---- 1) 细分 ----
    constexpr double targetSpacing = 32.0;

    // ---- 2) 曲率自适应去采样（selected：强制断点） ----
    constexpr double baseGap = 300.0;
    constexpr double minGap = 48.0;
    constexpr float  kCurv = 15.0f;
    const     size_t curvWin = 3;

    // ---- 3) Douglas-Peucker（在 dense 上全局递归） ----
    constexpr bool   enableDP = true;
    constexpr double dpEpsilon = 20.0;    // 点到线段距离阈值（世界单位）

    // ---- 4) 曲线弧长采样 ----
    constexpr int    samplesPerSeg = 16;     // Catmull-Rom 每段采样数

    // ---- 5) 引力源 ----
    constexpr float  baseWeight = 2.5f;

    constexpr double lookaheadFrac = 0.05;
    constexpr double lookaheadMin = 50.0;
    constexpr double lookaheadMax = 300.0;

    constexpr float  cornerAngleDeg = 20.0f;
    constexpr double cornerAheadFrac = 0.3;
    constexpr double cornerAheadMax = 400.0;
    constexpr double cornerTimeSigma = 0.7;
    constexpr float  cornerWeight = 1.8f;
    constexpr float  cornerRefDist = 1000.0f;

    constexpr double anchorDistFrac = 1.5;
    constexpr double anchorDistMax = 1000.0;
    constexpr double anchorDistAdd = 200.0;
    constexpr double anchorTimeSigma = 1.5;
    constexpr float  anchorWeight = 4.0f;
    constexpr float  anchorRefDist = 2500.0f;

    constexpr bool   enforceHemi = true;

    // ================================================================
    // 入口检查
    // ================================================================
    if (positions.size() < 2) { this->LogError("有效路径点不足"); return; }

    const double startTime = startFrame.time;
    const double duration = endFrame.time - startTime;
    if (duration <= 0.0) { this->LogError("首尾关键帧时间相同"); return; }

    const auto startDOF = startFrame.dof;
    const auto endDOF = endFrame.dof;

    // ---- 小工具 ----
    auto segLength = [](const DirectX::XMFLOAT3& a, const DirectX::XMFLOAT3& b) -> double {
        double x = (double)a.x - b.x;
        double y = (double)a.y - b.y;
        double z = (double)a.z - b.z;
        return std::sqrt(x * x + y * y + z * z);
        };
    auto lerpPos = [](const DirectX::XMFLOAT3& a, const DirectX::XMFLOAT3& b, double t) {
        return DirectX::XMFLOAT3{
            (float)(a.x + (b.x - a.x) * t),
            (float)(a.y + (b.y - a.y) * t),
            (float)(a.z + (b.z - a.z) * t) };
        };
    auto subPos = [](const DirectX::XMFLOAT3& a, const DirectX::XMFLOAT3& b) {
        return DirectX::XMFLOAT3{ a.x - b.x, a.y - b.y, a.z - b.z };
        };
    auto dotPos = [](const DirectX::XMFLOAT3& a, const DirectX::XMFLOAT3& b) {
        return a.x * b.x + a.y * b.y + a.z * b.z;
        };

    // ================================================================
    // ① 细分：段内等距插值，标记原始点（供日志诊断）
    // ================================================================
    std::vector<DirectX::XMFLOAT3> dense;
    std::vector<bool> isOriginal;
    dense.push_back(positions.front());
    isOriginal.push_back(true);
    for (size_t i = 1; i < positions.size(); ++i) {
        double len = segLength(positions[i - 1], positions[i]);
        if (len <= 1e-6) continue;
        size_t sub = std::max<size_t>(1, (size_t)std::ceil(len / targetSpacing));
        for (size_t k = 1; k <= sub; ++k) {
            double t = (double)k / (double)sub;
            dense.push_back(lerpPos(positions[i - 1], positions[i], t));
            isOriginal.push_back(k == sub);
        }
    }
    if (dense.size() < 2) { this->LogError("细分后点不足"); return; }

    std::vector<double> cumDist(dense.size(), 0.0);
    for (size_t i = 1; i < dense.size(); ++i)
        cumDist[i] = cumDist[i - 1] + segLength(dense[i - 1], dense[i]);
    const double totalDist = cumDist.back();
    if (totalDist <= 1e-6) { this->LogError("轨迹长度无效"); return; }

    // ================================================================
    // ② 曲率 + 曲率自适应去采样（selected）
    // ================================================================
    std::vector<float> curvature(dense.size(), 0.0f);
    for (size_t i = curvWin; i + curvWin < dense.size(); ++i) {
        auto d1 = subPos(dense[i], dense[i - curvWin]);
        auto d2 = subPos(dense[i + curvWin], dense[i]);
        float l1 = std::sqrt(dotPos(d1, d1));
        float l2 = std::sqrt(dotPos(d2, d2));
        if (l1 < 1e-6f || l2 < 1e-6f) continue;
        float c = std::clamp(dotPos(d1, d2) / (l1 * l2), -1.0f, 1.0f);
        curvature[i] = std::acos(c);
    }
    std::vector<float> curvSmooth = curvature;
    for (size_t i = 2; i + 2 < curvature.size(); ++i)
        curvSmooth[i] = (curvature[i - 2] + curvature[i - 1] + curvature[i]
            + curvature[i + 1] + curvature[i + 2]) / 5.0f;

    std::vector<size_t> selected;
    selected.push_back(0);
    size_t cur = 0;
    while (cur < dense.size() - 1) {
        float curv = curvSmooth[cur];
        double gap = baseGap / (1.0 + (double)kCurv * curv);
        gap = std::clamp(gap, minGap, baseGap);
        double targetArc = cumDist[cur] + gap;
        size_t next = cur + 1;
        while (next < dense.size() - 1 && cumDist[next] < targetArc) ++next;
        selected.push_back(next);
        cur = next;
    }

    // ================================================================
    // ③ Douglas-Peucker（dense 上递归，selected 仅作断点）
    // ----------------------------------------------------------------
    // dpRec 遍历 dense 中 (da, db) 之间的所有点，偏离线段最远的点
    // 若偏离 > dpEpsilon 则递归保留。拐角因偏离大自然保留，
    // 直段因偏离≈0 被压缩。selected 提供区间边界，避免长直段
    // 被删到只剩两个端点。
    // ================================================================
    std::vector<size_t> finalSelected;

    if (enableDP && dense.size() > 2) {
        auto ptSegDistSq = [&](const DirectX::XMFLOAT3& p,
            const DirectX::XMFLOAT3& a,
            const DirectX::XMFLOAT3& b) -> float {
                auto ab = subPos(b, a);
                auto ap = subPos(p, a);
                float abLenSq = dotPos(ab, ab);
                if (abLenSq < 1e-6f) return dotPos(ap, ap);
                float t = std::clamp(dotPos(ap, ab) / abLenSq, 0.0f, 1.0f);
                DirectX::XMFLOAT3 proj{ a.x + ab.x * t, a.y + ab.y * t, a.z + ab.z * t };
                auto d = subPos(p, proj);
                return dotPos(d, d);
            };

        std::function<void(size_t, size_t)> dpRec = [&](size_t da, size_t db) {
            if (db <= da + 1) return;
            float maxD = -1.0f;
            size_t maxDi = da;
            for (size_t di = da + 1; di < db; ++di) {
                float d = ptSegDistSq(dense[di], dense[da], dense[db]);
                if (d > maxD) { maxD = d; maxDi = di; }
            }
            if (maxDi == da) return;
            if (maxD > (float)(dpEpsilon * dpEpsilon)) {
                dpRec(da, maxDi);
                finalSelected.push_back(maxDi);   // dense 下标
                dpRec(maxDi, db);
            }
            };

        finalSelected.push_back(selected.front());
        for (size_t si = 0; si + 1 < selected.size(); ++si) {
            const size_t sa = selected[si];
            const size_t sb = selected[si + 1];
            dpRec(sa, sb);
            finalSelected.push_back(sb);
        }
        finalSelected.erase(std::unique(finalSelected.begin(), finalSelected.end()),
            finalSelected.end());
    }
    else {
        finalSelected = selected;
    }

    if (finalSelected.size() < 2) { this->LogError("DP 简化后点不足"); return; }

    const size_t K = finalSelected.size();

    // ---- 统计原始点保留比例（finalSelected 是 dense 下标） ----
    size_t origKept = 0;
    for (size_t di : finalSelected)
        if (isOriginal[di]) ++origKept;

    // ================================================================
    // ④ 关键帧位置 + 折线弧长
    // ================================================================
    std::vector<DirectX::XMFLOAT3> keyPos(K);
    std::vector<double> keyArc(K), keyTime(K);
    for (size_t i = 0; i < K; ++i) {
        keyPos[i] = dense[finalSelected[i]];
        keyArc[i] = cumDist[finalSelected[i]];
    }

    // ================================================================
    // ⑤ 按 Catmull-Rom 实际曲线弧长重分配时间
    // ----------------------------------------------------------------
    // CalculateFrame 用 Catmull-Rom 画位置，过冲使曲线长 > 折线弧长，
    // 且过冲量随间距变化（直段大、拐角小）。若按折线弧长分配时间，
    // 直段物理速度会偏慢、拐角偏快。这里采样每段真实曲线长度
    // sCurve，按 sCurve 分配时间，保证物理速度均匀。
    // ================================================================
    {
        std::vector<double> sCurve(K, 0.0);
        if (K >= 2) {
            for (size_t i = 0; i + 1 < K; ++i) {
                DirectX::XMVECTOR p0 = DirectX::XMLoadFloat3(&keyPos[i > 0 ? i - 1 : i]);
                DirectX::XMVECTOR p1 = DirectX::XMLoadFloat3(&keyPos[i]);
                DirectX::XMVECTOR p2 = DirectX::XMLoadFloat3(&keyPos[i + 1]);
                DirectX::XMVECTOR p3 = DirectX::XMLoadFloat3(
                    &keyPos[i + 2 < K ? i + 2 : i + 1]);

                DirectX::XMFLOAT3 prev{};
                DirectX::XMStoreFloat3(&prev, p1);
                double segLen = 0.0;
                for (int s = 1; s <= samplesPerSeg; ++s) {
                    float u = (float)s / (float)samplesPerSeg;
                    DirectX::XMVECTOR v = DirectX::XMVectorCatmullRom(p0, p1, p2, p3, u);
                    DirectX::XMFLOAT3 curPt{};
                    DirectX::XMStoreFloat3(&curPt, v);
                    segLen += segLength(prev, curPt);
                    prev = curPt;
                }
                sCurve[i + 1] = sCurve[i] + segLen;
            }
        }
        const double sTotal = sCurve.back();
        if (sTotal > 1e-6) {
            for (size_t k = 0; k < K; ++k)
                keyTime[k] = startTime + duration * (sCurve[k] / sTotal);
        }
        else {
            // 退化兜底
            for (size_t k = 0; k < K; ++k)
                keyTime[k] = startTime + duration * (keyArc[k] / totalDist);
        }
    }

    // ---- 弧长 → 时间 连续映射（引力源时间统一用这个） ----
    auto curveTimeAt = [&](double arc) -> double {
        if (arc <= keyArc.front()) return keyTime.front();
        if (arc >= keyArc.back())  return keyTime.back();
        auto it = std::lower_bound(keyArc.begin(), keyArc.end(), arc);
        size_t j = (size_t)std::distance(keyArc.begin(), it);
        if (j == 0 || j >= keyArc.size()) return keyTime.front();
        double segArc = keyArc[j] - keyArc[j - 1];
        double r = segArc > 1e-9 ? (arc - keyArc[j - 1]) / segArc : 0.0;
        r = std::clamp(r, 0.0, 1.0);
        return keyTime[j - 1] + (keyTime[j] - keyTime[j - 1]) * r;
        };

    // ================================================================
    // ⑥ 前视点（基于弧长，与时间无关）
    // ================================================================
    const double lookaheadDist =
        std::clamp(totalDist * lookaheadFrac, lookaheadMin, lookaheadMax);

    std::vector<DirectX::XMFLOAT3> lookaheadPoints(K);
    for (size_t k = 0; k < K; ++k) {
        double targetArc = keyArc[k] + lookaheadDist;
        if (targetArc >= totalDist) { lookaheadPoints[k] = dense.back(); continue; }
        auto it = std::lower_bound(cumDist.begin(), cumDist.end(), targetArc);
        size_t j = (size_t)std::distance(cumDist.begin(), it);
        if (j == 0) j = 1;
        if (j >= dense.size()) j = dense.size() - 1;
        double segLen = cumDist[j] - cumDist[j - 1];
        double r = segLen > 1e-9 ? (targetArc - cumDist[j - 1]) / segLen : 0.0;
        r = std::clamp(r, 0.0, 1.0);
        lookaheadPoints[k] = lerpPos(dense[j - 1], dense[j], r);
    }

    // ================================================================
    // ⑦ 引力源
    // ================================================================
    struct GravitySource {
        DirectX::XMFLOAT3 position;
        double centerTime;
        double timeSigma;
        float  weight;
        float  refDist;
    };
    std::vector<GravitySource> sources;

    // 7.1 拐角预视源（在 dense 上检测）
    {
        float cornerAngleThresh = DirectX::XMConvertToRadians(cornerAngleDeg);
        double cornerAheadDist = std::min(cornerAheadMax, totalDist * cornerAheadFrac);
        size_t cornerWin = std::max<size_t>(2,
            (size_t)std::round(std::max(80.0, lookaheadDist * 0.6) / targetSpacing));

        if (dense.size() > cornerWin * 2 + 1) {
            std::vector<size_t> corners;
            for (size_t i = cornerWin; i + cornerWin < dense.size(); ++i) {
                auto d1 = subPos(dense[i], dense[i - cornerWin]);
                auto d2 = subPos(dense[i + cornerWin], dense[i]);
                float l1 = std::sqrt(dotPos(d1, d1));
                float l2 = std::sqrt(dotPos(d2, d2));
                if (l1 < 1e-6f || l2 < 1e-6f) continue;
                float c = std::clamp(dotPos(d1, d2) / (l1 * l2), -1.0f, 1.0f);
                if (std::acos(c) > cornerAngleThresh) {
                    if (!corners.empty() && i - corners.back() < cornerWin * 2) continue;
                    corners.push_back(i);
                }
            }
            for (size_t c : corners) {
                const auto& p0 = dense[c];
                const auto& p1 = dense[std::min(c + cornerWin, dense.size() - 1)];
                auto dir = subPos(p1, p0);
                float len = std::sqrt(dotPos(dir, dir));
                if (len < 1e-6f) continue;
                dir.x /= len; dir.y /= len; dir.z /= len;
                sources.push_back({
                    { p0.x + (float)(dir.x * cornerAheadDist),
                      p0.y + (float)(dir.y * cornerAheadDist),
                      p0.z + (float)(dir.z * cornerAheadDist) },
                    curveTimeAt(cumDist[c]),
                    cornerTimeSigma, cornerWeight, cornerRefDist
                    });
            }
        }
    }

    // 7.2 首尾锚定源
    {
        DirectX::XMFLOAT3 fs, fe;
        DirectX::XMStoreFloat3(&fs, DirectX::XMVector3Rotate(
            DirectX::XMVectorSet(1, 0, 0, 0), startFrame.RotationQuat));
        DirectX::XMStoreFloat3(&fe, DirectX::XMVector3Rotate(
            DirectX::XMVectorSet(1, 0, 0, 0), endFrame.RotationQuat));

        double anchorDist = std::min(anchorDistMax,
            totalDist * anchorDistFrac + anchorDistAdd);
        const auto& ps = keyPos.front();
        const auto& pe = keyPos.back();

        sources.push_back({
            { ps.x + (float)(fs.x * anchorDist),
              ps.y + (float)(fs.y * anchorDist),
              ps.z + (float)(fs.z * anchorDist) },
            curveTimeAt(0.0),
            anchorTimeSigma, anchorWeight, anchorRefDist
            });
        sources.push_back({
            { pe.x + (float)(fe.x * anchorDist),
              pe.y + (float)(fe.y * anchorDist),
              pe.z + (float)(fe.z * anchorDist) },
            curveTimeAt(totalDist),
            anchorTimeSigma, anchorWeight, anchorRefDist
            });
    }

    // ================================================================
    // ⑧ 引力合成朝向（keyTime 已是重分配后的时间）
    // ================================================================
    std::vector<DirectX::XMVECTOR> rotQuats(K);
    DirectX::XMVECTOR prevQuat = DirectX::XMQuaternionIdentity();

    for (size_t k = 0; k < K; ++k) {
        const auto& p = keyPos[k];
        const double t = keyTime[k];

        // 8.1 前视切线
        DirectX::XMFLOAT3 baseDir = subPos(lookaheadPoints[k], p);
        float baseLen = std::sqrt(dotPos(baseDir, baseDir));
        if (baseLen < 1e-3f) {
            if (k == 0)                 baseDir = subPos(keyPos[1], keyPos[0]);
            else if (k + 1 == K)        baseDir = subPos(keyPos[k], keyPos[k - 1]);
            else                        baseDir = subPos(keyPos[k + 1], keyPos[k - 1]);
            baseLen = std::sqrt(dotPos(baseDir, baseDir));
            if (baseLen < 1e-3f) baseDir = { 1.0f, 0.0f, 0.0f };
            else { baseDir.x /= baseLen; baseDir.y /= baseLen; baseDir.z /= baseLen; }
        }
        else {
            baseDir.x /= baseLen; baseDir.y /= baseLen; baseDir.z /= baseLen;
        }

        // 8.2 引力合力
        DirectX::XMFLOAT3 V = {
            baseDir.x * baseWeight,
            baseDir.y * baseWeight,
            baseDir.z * baseWeight
        };
        for (const auto& src : sources) {
            double dt = (t - src.centerTime) / src.timeSigma;
            double w_t = std::exp(-dt * dt);
            if (w_t < 0.01) continue;
            float dx = src.position.x - p.x;
            float dy = src.position.y - p.y;
            float dz = src.position.z - p.z;
            float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (dist < 1e-3f) continue;
            float dn = dist / src.refDist;
            float w = (float)w_t / (1.0f + dn * dn) * src.weight;
            V.x += dx / dist * w;
            V.y += dy / dist * w;
            V.z += dz / dist * w;
        }

        // 8.3 归一化 → 四元数
        float vLen = std::sqrt(V.x * V.x + V.y * V.y + V.z * V.z);
        DirectX::XMFLOAT3 dir = (vLen < 1e-6f)
            ? baseDir
            : DirectX::XMFLOAT3{ V.x / vLen, V.y / vLen, V.z / vLen };

        DirectX::XMFLOAT3 euler{};
        MulNX::Math::CSDirToEuler(dir, euler);
        euler.z = 0.0f;
        DirectX::XMVECTOR q = DirectX::XMQuaternionNormalize(
            MulNX::Math::CSEulerToQuatVec(euler));

        // 8.4 半球对齐（Squad 插值需要）
        if (enforceHemi && k > 0) {
            float dot = DirectX::XMVectorGetX(
                DirectX::XMQuaternionDot(prevQuat, q));
            if (dot < 0.0f) q = DirectX::XMVectorNegate(q);
        }
        prevQuat = q;
        rotQuats[k] = q;
    }

    // ================================================================
    // ⑨ 写关键帧
    // ----------------------------------------------------------------
    // 时间 = keyTime（按曲线弧长重分配，物理速度均匀）
    // FOV/DOF = 按折线弧长比例（视觉上随路程变化，与曲线过冲无关）
    // ================================================================
    std::vector<MulNX::Math::CameraKeyframe> generatedKeyframes;
    generatedKeyframes.reserve(K);
    for (size_t k = 0; k < K; ++k) {
        const float arcRatio = (float)(keyArc[k] / totalDist);
        MulNX::Math::CameraKeyframe kf{};
        kf.PositionAndFOV = DirectX::XMVectorSet(
            keyPos[k].x, keyPos[k].y, keyPos[k].z,
            startFrame.GetFOV() + (endFrame.GetFOV() - startFrame.GetFOV()) * arcRatio);
        kf.RotationQuat = rotQuats[k];
        kf.dof = DirectX::XMVectorLerp(startDOF, endDOF, arcRatio);
        kf.time = keyTime[k];
        generatedKeyframes.push_back(std::move(kf));
    }

    campath.Clear();
    for (const auto& kf : generatedKeyframes)
        campath.AddKeyframe(kf);

    this->LogSucc(std::format(
        "运镜轨迹：{}，原始点：{}，细分：{}，去采样：{}，DP后关键帧：{}（原始点保留 {}/{}），引力源：{}",
        campath.GetName(), positions.size(), dense.size(),
        selected.size(), K, origKept, positions.size(), sources.size()));
}