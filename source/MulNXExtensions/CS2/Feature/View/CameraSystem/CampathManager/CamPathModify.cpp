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

#include "CampathManager.hpp"
#include <Intro/HookView/HookView.hpp>
#include <algorithm>
#include <cmath>
#include <functional>
#include <numeric>
#include <vector>
#include <string>

void CampathManager::CampathGenerateKeyframes(FreeCameraPath& campath,
    const MulNX::Math::CameraKeyframe& startFrame,
    const MulNX::Math::CameraKeyframe& endFrame,
    const std::vector<DirectX::XMFLOAT3>& positions) {

    using DirectX::XMFLOAT3;
    using DirectX::XMVECTOR;

    // =========================================================
    // 常量区
    // =========================================================
    constexpr double dsTarget = 32.0;        // 输入重采样间距
    constexpr double dsOut = 32.0;           // 输出重采样间距
    constexpr double epsDup = 1.0;           // 去重阈值
    constexpr double epsGeom = 20.0;         // VADP 几何阈值
    constexpr double Wmerge = 80.0;          // 拐角聚类弧长距离
    constexpr double Rmin = 5.0;             // 低于此半径保留尖角
    constexpr double Rdesign = 120.0;        // 设计圆角半径
    constexpr float  inflateMax = 100.0f;    // 外推上限
    constexpr float  inflateStep = 20.0f;
    constexpr int    samplesPerSeg = 16;     // Catmull-Rom 采样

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
    // 几何工具
    // =========================================================
    auto sub3 = [](const XMFLOAT3& a, const XMFLOAT3& b) -> XMFLOAT3 {
        return { a.x - b.x, a.y - b.y, a.z - b.z }; };
    auto add3 = [](const XMFLOAT3& a, const XMFLOAT3& b) -> XMFLOAT3 {
        return { a.x + b.x, a.y + b.y, a.z + b.z }; };
    auto mul3 = [](const XMFLOAT3& a, float s) -> XMFLOAT3 {
        return { a.x * s, a.y * s, a.z * s }; };
    auto dot3 = [](const XMFLOAT3& a, const XMFLOAT3& b) -> float {
        return a.x * b.x + a.y * b.y + a.z * b.z; };
    auto len3 = [](const XMFLOAT3& a) -> float {
        return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); };
    auto dist3 = [&](const XMFLOAT3& a, const XMFLOAT3& b) -> float {
        return len3(sub3(a, b)); };
    auto norm3 = [&](const XMFLOAT3& a) -> XMFLOAT3 {
        float l = len3(a);
        if (l < 1e-9f) return { 1.0f, 0.0f, 0.0f };
        return { a.x / l, a.y / l, a.z / l }; };
    auto lerp3 = [](const XMFLOAT3& a, const XMFLOAT3& b, double t) -> XMFLOAT3 {
        return { (float)(a.x + (b.x - a.x) * t),
                 (float)(a.y + (b.y - a.y) * t),
                 (float)(a.z + (b.z - a.z) * t) }; };
    auto ptSegDistSq = [&](const XMFLOAT3& p, const XMFLOAT3& a, const XMFLOAT3& b) -> float {
        auto ab = sub3(b, a); auto ap = sub3(p, a);
        float abLenSq = dot3(ab, ab);
        if (abLenSq < 1e-9f) return dot3(ap, ap);
        float t = std::clamp(dot3(ap, ab) / abLenSq, 0.0f, 1.0f);
        XMFLOAT3 proj{ a.x + ab.x * t, a.y + ab.y * t, a.z + ab.z * t };
        auto d = sub3(p, proj);
        return dot3(d, d); };

    auto slerpDir = [](const XMFLOAT3& u1, const XMFLOAT3& u2, float t, float theta) -> XMFLOAT3 {
        float s = std::sin(theta);
        if (s < 1e-6f) return u1;
        float w1 = std::sin((1.0f - t) * theta) / s;
        float w2 = std::sin(t * theta) / s;
        return { w1 * u1.x + w2 * u2.x,
                 w1 * u1.y + w2 * u2.y,
                 w1 * u1.z + w2 * u2.z }; };

    // segmentFree：短弦短路 + 长弦失败兜底
    // silent=true 时不打印失败日志（MIA 试探用）
    auto segmentFree = [&](const XMFLOAT3& a, const XMFLOAT3& b, bool silent = false) -> bool {
        float d = dist3(a, b);
        if (d < 24.0f) return true;
        auto path = this->pSpatialProbeService->GetPathfindNodePositions(a, b);
        if (path.empty()) {
            if (!silent)
                this->LogError(std::format("segmentFree 查询失败: 距离={:.1f}", d));
            return d < 48.0f;
        }
        return path.size() == 2;
        };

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
    // L0+L1: 去重 + 等弧长重采样 → uniform
    // =========================================================
    std::vector<XMFLOAT3> dedup;
    dedup.reserve(positions.size());
    dedup.push_back(positions.front());
    for (size_t i = 1; i < positions.size(); ++i)
        if (dist3(dedup.back(), positions[i]) > (float)epsDup)
            dedup.push_back(positions[i]);
    if (dedup.size() < 2) { this->LogError("去重后点不足"); return; }

    std::vector<double> dedupCum(dedup.size(), 0.0);
    for (size_t i = 1; i < dedup.size(); ++i)
        dedupCum[i] = dedupCum[i - 1] + dist3(dedup[i - 1], dedup[i]);
    const double totalLen = dedupCum.back();
    if (totalLen <= 1e-6) { this->LogError("轨迹长度无效"); return; }

    int N = (int)std::clamp(std::ceil(totalLen / dsTarget), 4.0, 4096.0);
    std::vector<XMFLOAT3> uniform;
    uniform.reserve(N + 1);
    {
        size_t seg = 1;
        for (int i = 0; i <= N; ++i) {
            double s = totalLen * i / N;
            while (seg < dedup.size() - 1 && dedupCum[seg] < s) ++seg;
            double segLen = dedupCum[seg] - dedupCum[seg - 1];
            double t = segLen > 1e-9 ? (s - dedupCum[seg - 1]) / segLen : 0.0;
            uniform.push_back(lerp3(dedup[seg - 1], dedup[seg],
                std::clamp(t, 0.0, 1.0)));
        }
    }
    const size_t M = uniform.size();

    // =========================================================
    // L2: VADP（DP + 射线判据）
    // =========================================================
    struct Kept { XMFLOAT3 p; bool isCorner; float dev; };
    std::vector<Kept> kept;

    std::function<void(size_t, size_t)> dpRec = [&](size_t a, size_t b) {
        if (b <= a + 1) return;
        float maxDev = -1.0f; size_t maxDi = a;
        for (size_t i = a + 1; i < b; ++i) {
            float d = ptSegDistSq(uniform[i], uniform[a], uniform[b]);
            if (d > maxDev) { maxDev = d; maxDi = i; }
        }
        bool chordFree = segmentFree(uniform[a], uniform[b]);
        if (chordFree && maxDev <= (float)(epsGeom * epsGeom)) return;
        dpRec(a, maxDi);
        kept.push_back({ uniform[maxDi], !chordFree, std::sqrt(std::max(0.0f, maxDev)) });
        dpRec(maxDi, b);
        };
    kept.push_back({ uniform.front(), false, 0.0f });
    dpRec(0, M - 1);
    kept.push_back({ uniform.back(), false, 0.0f });

    if (kept.size() < 2) { this->LogError("VADP 后点不足"); return; }
    const size_t K = kept.size();

    // =========================================================
    // L3: 拐角聚类
    // =========================================================
    std::vector<double> keptCum(K, 0.0);
    for (size_t i = 1; i < K; ++i)
        keptCum[i] = keptCum[i - 1] + dist3(kept[i - 1].p, kept[i].p);

    std::vector<size_t> cornerReps;
    for (size_t i = 0; i < K; ++i) {
        if (!kept[i].isCorner) continue;
        if (cornerReps.empty() || keptCum[i] - keptCum[cornerReps.back()] > Wmerge)
            cornerReps.push_back(i);
        else if (kept[i].dev > kept[cornerReps.back()].dev)
            cornerReps.back() = i;
    }

    // =========================================================
    // L4: MIA 圆角（含外推）
    // =========================================================
    std::vector<XMFLOAT3> finalPoints;
    finalPoints.reserve(K * 8);

    std::vector<bool> isRep(K, false);
    for (size_t ci : cornerReps) isRep[ci] = true;

    size_t inflationCount = 0;

    for (size_t i = 0; i < K; ++i) {
        if (!isRep[i] || i == 0 || i + 1 >= K) {
            finalPoints.push_back(kept[i].p);
            continue;
        }

        const XMFLOAT3& C = kept[i].p;
        const XMFLOAT3& Pprev = kept[i - 1].p;
        const XMFLOAT3& Pnext = kept[i + 1].p;

        XMFLOAT3 v1 = norm3(sub3(C, Pprev));
        XMFLOAT3 v2 = norm3(sub3(Pnext, C));
        float beta = std::acos(std::clamp(dot3(v1, v2), -1.0f, 1.0f));
        if (beta < 0.05f || beta > DirectX::XM_PI - 0.05f) {
            finalPoints.push_back(C); continue;
        }
        float theta = DirectX::XM_PI - beta;
        float tanHalf = std::tan(theta * 0.5f);
        float sinHalf = std::sin(theta * 0.5f);
        if (tanHalf < 1e-3f || sinHalf < 1e-3f) {
            finalPoints.push_back(C); continue;
        }

        XMFLOAT3 bis = norm3(add3(mul3(v1, -1.0f), v2));  // 拐弯外侧方向

        // ---- 外推 C（Clearance Inflation）----
        XMFLOAT3 Cc = C;
        {
            float tUse = 0.0f;
            for (float t = inflateStep; t <= inflateMax; t += inflateStep) {
                XMFLOAT3 cand = add3(C, mul3(bis, t));
                if (segmentFree(Pprev, cand, true) && segmentFree(cand, Pnext, true))
                    tUse = t;
                else break;
            }
            if (tUse > 1.0f) {
                Cc = add3(C, mul3(bis, tUse));
                ++inflationCount;
            }
        }

        float segIn = dist3(Pprev, Cc);
        float segOut = dist3(Cc, Pnext);

        // ---- 圆弧验证 ----
        auto arcOk = [&](float R) -> bool {
            float d = R / tanHalf;
            if (d > 0.4f * std::min(segIn, segOut)) return false;
            XMFLOAT3 P1 = sub3(Cc, mul3(v1, d));
            XMFLOAT3 P2 = add3(Cc, mul3(v2, d));
            XMFLOAT3 O = add3(Cc, mul3(bis, R / sinHalf));
            XMFLOAT3 u1 = norm3(sub3(P1, O));
            XMFLOAT3 u2 = norm3(sub3(P2, O));
            float arcTheta = std::acos(std::clamp(dot3(u1, u2), -1.0f, 1.0f));
            XMFLOAT3 mid = add3(O, mul3(slerpDir(u1, u2, 0.5f, arcTheta), R));
            return segmentFree(P1, mid, true) && segmentFree(mid, P2, true);
            };

        // ---- 二分 R ----
        float Rmax = std::min((float)Rdesign, 0.4f * std::min(segIn, segOut) * tanHalf);
        float Rlo = 0.0f, Rhi = Rmax;
        for (int it = 0; it < 8; ++it) {
            float Rm = 0.5f * (Rlo + Rhi);
            if (arcOk(Rm)) Rlo = Rm;
            else           Rhi = Rm;
            if (Rhi - Rlo < 2.0f) break;
        }
        float R = Rlo;

        if (R < (float)Rmin) {
            finalPoints.push_back(Cc);   // 保留（可能已外推的）尖角
            continue;
        }

        // ---- 生成圆弧采样点 ----
        float d = R / tanHalf;
        XMFLOAT3 P1 = sub3(Cc, mul3(v1, d));
        XMFLOAT3 P2 = add3(Cc, mul3(v2, d));
        XMFLOAT3 O = add3(Cc, mul3(bis, R / sinHalf));
        XMFLOAT3 u1 = norm3(sub3(P1, O));
        XMFLOAT3 u2 = norm3(sub3(P2, O));
        float arcTheta = std::acos(std::clamp(dot3(u1, u2), -1.0f, 1.0f));
        double arcLen = (double)R * arcTheta;
        int nSegs = std::max(2, (int)std::ceil(arcLen / dsTarget));
        for (int kk = 0; kk <= nSegs; ++kk) {
            float t = (float)kk / (float)nSegs;
            XMFLOAT3 dir = slerpDir(u1, u2, t, arcTheta);
            finalPoints.push_back(add3(O, mul3(dir, R)));
        }
    }

    if (finalPoints.size() < 2) { this->LogError("圆角后点不足"); return; }
    const size_t F0 = finalPoints.size();

    // =========================================================
    // L5: 输出重采样（限制 Catmull-Rom 过冲）
    // =========================================================
    std::vector<XMFLOAT3> keyPositions;
    {
        std::vector<double> cum(F0, 0.0);
        for (size_t i = 1; i < F0; ++i)
            cum[i] = cum[i - 1] + dist3(finalPoints[i - 1], finalPoints[i]);
        double total = cum.back();
        int Nout = (int)std::clamp(std::ceil(total / dsOut), 4.0, 8192.0);
        keyPositions.reserve(Nout + 1);
        size_t seg = 1;
        for (int i = 0; i <= Nout; ++i) {
            double s = total * i / Nout;
            while (seg < F0 - 1 && cum[seg] < s) ++seg;
            double segLen = cum[seg] - cum[seg - 1];
            double r = segLen > 1e-9 ? (s - cum[seg - 1]) / segLen : 0.0;
            keyPositions.push_back(lerp3(finalPoints[seg - 1], finalPoints[seg],
                std::clamp(r, 0.0, 1.0)));
        }
    }
    const size_t F = keyPositions.size();
    if (F < 2) { this->LogError("重采样后点不足"); return; }

    // =========================================================
    // L6: 时间（Catmull-Rom 真实弧长）
    // =========================================================
    std::vector<double> keyArc(F, 0.0);
    for (size_t i = 1; i < F; ++i)
        keyArc[i] = keyArc[i - 1] + dist3(keyPositions[i - 1], keyPositions[i]);
    const double finalTotal = keyArc.back();
    if (finalTotal <= 1e-6) { this->LogError("最终路径长度无效"); return; }

    std::vector<double> keyTime(F, 0.0);
    {
        std::vector<double> sCurve(F, 0.0);
        for (size_t i = 0; i + 1 < F; ++i) {
            XMVECTOR p0 = DirectX::XMLoadFloat3(&keyPositions[i > 0 ? i - 1 : i]);
            XMVECTOR p1 = DirectX::XMLoadFloat3(&keyPositions[i]);
            XMVECTOR p2 = DirectX::XMLoadFloat3(&keyPositions[i + 1]);
            XMVECTOR p3 = DirectX::XMLoadFloat3(&keyPositions[i + 2 < F ? i + 2 : i + 1]);
            XMFLOAT3 prev = keyPositions[i];
            double segLen = 0.0;
            for (int s = 1; s <= samplesPerSeg; ++s) {
                float u = (float)s / (float)samplesPerSeg;
                XMVECTOR v = DirectX::XMVectorCatmullRom(p0, p1, p2, p3, u);
                XMFLOAT3 cur{}; DirectX::XMStoreFloat3(&cur, v);
                segLen += dist3(prev, cur);
                prev = cur;
            }
            sCurve[i + 1] = sCurve[i] + segLen;
        }
        double sTotal = sCurve.back();
        for (size_t k = 0; k < F; ++k) {
            double ratio = sTotal > 1e-6 ? sCurve[k] / sTotal : keyArc[k] / finalTotal;
            keyTime[k] = startTime + duration * ratio;
        }
    }

    // =========================================================
    // L7: 朝向（基础 lookahead + 双锚定）
    // =========================================================
    const double lookaheadDist =
        std::clamp(finalTotal * lookaheadFrac, lookaheadMin, lookaheadMax);

    auto lookaheadAt = [&](size_t k) -> XMFLOAT3 {
        double targetArc = keyArc[k] + lookaheadDist;
        if (targetArc >= finalTotal) return keyPositions.back();
        auto it = std::lower_bound(keyArc.begin(), keyArc.end(), targetArc);
        size_t j = (size_t)std::distance(keyArc.begin(), it);
        if (j == 0) j = 1;
        if (j >= F) j = F - 1;
        double segLen = keyArc[j] - keyArc[j - 1];
        double r = segLen > 1e-9 ? (targetArc - keyArc[j - 1]) / segLen : 0.0;
        return lerp3(keyPositions[j - 1], keyPositions[j], std::clamp(r, 0.0, 1.0));
        };

    struct AnchorSrc { XMFLOAT3 pos; double center; double sigma; float weight; };
    std::vector<AnchorSrc> anchors;
    {
        XMFLOAT3 fs{}, fe{};
        DirectX::XMStoreFloat3(&fs, DirectX::XMVector3Rotate(
            DirectX::XMVectorSet(1, 0, 0, 0), startFrame.RotationQuat));
        DirectX::XMStoreFloat3(&fe, DirectX::XMVector3Rotate(
            DirectX::XMVectorSet(1, 0, 0, 0), endFrame.RotationQuat));

        double anchorDist = std::min(anchorDistMax,
            finalTotal * anchorDistFrac + anchorDistAdd);
        anchors.push_back({ add3(keyPositions.front(), mul3(fs, (float)anchorDist)),
                            0.0, anchorSigma, anchorWeight });
        anchors.push_back({ add3(keyPositions.back(), mul3(fe, (float)anchorDist)),
                            1.0, anchorSigma, anchorWeight });
    }

    std::vector<XMFLOAT3> pLook(F);
    for (size_t k = 0; k < F; ++k) {
        const XMFLOAT3& P = keyPositions[k];
        const double u_s = keyArc[k] / finalTotal;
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

    // 时域平滑
    std::vector<XMFLOAT3> pLookSmooth(F);
    int half = smoothWin / 2;
    for (size_t k = 0; k < F; ++k) {
        XMFLOAT3 sum{ 0,0,0 }; int cnt = 0;
        for (int d = -half; d <= half; ++d) {
            int j = (int)k + d;
            if (j < 0 || j >= (int)F) continue;
            sum = add3(sum, pLook[j]); ++cnt;
        }
        pLookSmooth[k] = mul3(sum, 1.0f / std::max(cnt, 1));
    }

    // 生成四元数
    std::vector<XMVECTOR> rotQuats(F);
    XMVECTOR prevQuat = DirectX::XMQuaternionIdentity();
    for (size_t k = 0; k < F; ++k) {
        XMFLOAT3 dir = sub3(pLookSmooth[k], keyPositions[k]);
        float dl = len3(dir);
        if (dl < 1e-3f) {
            if (k + 1 < F) dir = sub3(keyPositions[k + 1], keyPositions[k]);
            else if (k > 0) dir = sub3(keyPositions[k], keyPositions[k - 1]);
            else dir = { 1,0,0 };
            dl = len3(dir);
            if (dl < 1e-3f) dir = { 1,0,0 };
            else dir = mul3(dir, 1.0f / dl);
        }
        else dir = mul3(dir, 1.0f / dl);

        XMFLOAT3 euler{};
        MulNX::Math::CSDirToEuler(dir, euler);
        euler.z = 0.0f;
        XMVECTOR q = DirectX::XMQuaternionNormalize(
            MulNX::Math::CSEulerToQuatVec(euler));
        if (k > 0) {
            float dot = DirectX::XMVectorGetX(DirectX::XMQuaternionDot(prevQuat, q));
            if (dot < 0.0f) q = DirectX::XMVectorNegate(q);
        }
        prevQuat = q;
        rotQuats[k] = q;
    }

    // =========================================================
    // L8: 写关键帧
    // =========================================================
    std::vector<MulNX::Math::CameraKeyframe> generated;
    generated.reserve(F);
    const float startFOV = startFrame.GetFOV();
    const float endFOV = endFrame.GetFOV();
    for (size_t k = 0; k < F; ++k) {
        const float arcRatio = (float)(keyArc[k] / finalTotal);
        MulNX::Math::CameraKeyframe kf{};
        kf.PositionAndFOV = DirectX::XMVectorSet(
            keyPositions[k].x, keyPositions[k].y, keyPositions[k].z,
            startFOV + (endFOV - startFOV) * arcRatio);
        kf.RotationQuat = rotQuats[k];
        kf.dof = DirectX::XMVectorLerp(startDOF, endDOF, arcRatio);
        kf.time = keyTime[k];
        generated.push_back(std::move(kf));
    }

    campath.Clear();
    for (const auto& kf : generated) campath.AddKeyframe(kf);

    this->LogSucc(std::format(
        "运镜轨迹：{}，原始点：{}，去重：{}，重采样：{}，VADP：{}，拐角：{}，外推成功：{}，圆角后点：{}，最终关键帧：{}",
        campath.GetName(), positions.size(), dedup.size(), M,
        K, cornerReps.size(), inflationCount, F0, F));
}