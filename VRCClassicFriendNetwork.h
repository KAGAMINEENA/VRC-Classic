#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// Win32 版 Friend Network で共有する、依存関係のないデータ構造とレイアウト処理。
// ForceAtlas2 風の力学レイアウトを行い、最後にグリッド方式の Noverlap 処理をかける。
// コミュニティ情報は色分けと任意の間隔調整に使うだけで、
// ノードを決まった円周上へ並べる用途には使わない。
struct FriendNetworkNode {
    std::string id;
    std::wstring name;
    int degree = 0;
    int community = 0;
    double x = 0.5;
    double y = 0.5;
};

struct FriendNetworkEdge {
    std::size_t a = 0;
    std::size_t b = 0;
};

namespace VRCClassicFriendNetworkLayoutDetail {

struct QuadCell {
    double cx = 0.0;
    double cy = 0.0;
    double half = 0.0;
    double mass = 0.0;
    double massX = 0.0;
    double massY = 0.0;
    std::array<int, 4> child{{-1, -1, -1, -1}};
    std::vector<std::size_t> bucket;
};

inline double clamp(double value, double low, double high) {
    return (std::max)(low, (std::min)(high, value));
}

inline std::uint64_t stableHash(const std::string& value, std::size_t fallback) {
    std::uint64_t hash = 1469598103934665603ull;
    if (value.empty()) {
        hash ^= static_cast<std::uint64_t>(fallback + 1);
        hash *= 1099511628211ull;
        return hash;
    }
    for (unsigned char ch : value) {
        hash ^= ch;
        hash *= 1099511628211ull;
    }
    return hash;
}

inline int buildQuadTree(std::vector<QuadCell>& cells,
                         const std::vector<std::size_t>& indices,
                         const std::vector<double>& x,
                         const std::vector<double>& y,
                         const std::vector<double>& mass,
                         double cx, double cy, double half, int depth) {
    const int cellIndex = static_cast<int>(cells.size());
    cells.emplace_back();
    cells[static_cast<std::size_t>(cellIndex)].cx = cx;
    cells[static_cast<std::size_t>(cellIndex)].cy = cy;
    cells[static_cast<std::size_t>(cellIndex)].half = half;

    double totalMass = 0.0, weightedX = 0.0, weightedY = 0.0;
    for (std::size_t index : indices) {
        totalMass += mass[index];
        weightedX += x[index] * mass[index];
        weightedY += y[index] * mass[index];
    }
    QuadCell& initial = cells[static_cast<std::size_t>(cellIndex)];
    initial.mass = totalMass;
    initial.massX = totalMass > 0.0 ? weightedX / totalMass : cx;
    initial.massY = totalMass > 0.0 ? weightedY / totalMass : cy;

    if (indices.size() <= 4 || depth >= 22 || half < 1e-7) {
        initial.bucket = indices;
        return cellIndex;
    }

    std::array<std::vector<std::size_t>, 4> partitions;
    for (std::size_t index : indices) {
        const int quadrant = (x[index] >= cx ? 1 : 0) | (y[index] >= cy ? 2 : 0);
        partitions[static_cast<std::size_t>(quadrant)].push_back(index);
    }
    bool canSplit = false;
    for (const auto& part : partitions) if (!part.empty() && part.size() < indices.size()) canSplit = true;
    if (!canSplit) {
        cells[static_cast<std::size_t>(cellIndex)].bucket = indices;
        return cellIndex;
    }

    const double childHalf = half * 0.5;
    for (int quadrant = 0; quadrant < 4; ++quadrant) {
        const auto& part = partitions[static_cast<std::size_t>(quadrant)];
        if (part.empty()) continue;
        const double childX = cx + ((quadrant & 1) ? childHalf : -childHalf);
        const double childY = cy + ((quadrant & 2) ? childHalf : -childHalf);
        const int childIndex = buildQuadTree(cells, part, x, y, mass,
                                             childX, childY, childHalf, depth + 1);
        cells[static_cast<std::size_t>(cellIndex)].child[static_cast<std::size_t>(quadrant)] = childIndex;
    }
    return cellIndex;
}

inline void accumulateRepulsion(const std::vector<QuadCell>& cells, int cellIndex,
                                std::size_t subject, double px, double py, double subjectMass,
                                const std::vector<double>& x, const std::vector<double>& y,
                                const std::vector<double>& mass, double scalingRatio,
                                double thetaSquared, double& fx, double& fy) {
    if (cellIndex < 0) return;
    const QuadCell& cell = cells[static_cast<std::size_t>(cellIndex)];
    const double dx = px - cell.massX;
    const double dy = py - cell.massY;
    const double distanceSquared = dx * dx + dy * dy + 1e-9;
    const bool isLeaf = cell.child[0] < 0 && cell.child[1] < 0 &&
                        cell.child[2] < 0 && cell.child[3] < 0;

    if (isLeaf) {
        for (std::size_t other : cell.bucket) {
            if (other == subject) continue;
            const double ox = px - x[other];
            const double oy = py - y[other];
            const double d2 = ox * ox + oy * oy + 1e-6;
            const double factor = scalingRatio * subjectMass * mass[other] / d2;
            fx += ox * factor;
            fy += oy * factor;
        }
        return;
    }

    const bool containsSubject = std::fabs(px - cell.cx) <= cell.half &&
                                 std::fabs(py - cell.cy) <= cell.half;
    const double widthSquared = (2.0 * cell.half) * (2.0 * cell.half);
    if (!containsSubject && widthSquared / distanceSquared < thetaSquared) {
        const double factor = scalingRatio * subjectMass * cell.mass / distanceSquared;
        fx += dx * factor;
        fy += dy * factor;
        return;
    }
    for (int child : cell.child) {
        if (child >= 0)
            accumulateRepulsion(cells, child, subject, px, py, subjectMass,
                                x, y, mass, scalingRatio, thetaSquared, fx, fy);
    }
}

inline std::uint64_t gridKey(long long gx, long long gy) {
    const std::uint64_t ux = static_cast<std::uint32_t>(static_cast<std::int32_t>(gx));
    const std::uint64_t uy = static_cast<std::uint32_t>(static_cast<std::int32_t>(gy));
    return (ux << 32) | uy;
}

inline void runNoverlap(std::vector<double>& x, std::vector<double>& y,
                        const std::vector<double>& radii, double ratio, double margin) {
    const std::size_t count = x.size();
    if (count < 2) return;
    const double maxRadius = radii.empty() ? 1.0 : *std::max_element(radii.begin(), radii.end());
    const double cellSize = (std::max)(1.0, maxRadius * 2.0 * 1.35 + margin);
    const int iterations = static_cast<int>(clamp(std::round(std::sqrt(static_cast<double>(count)) * 6.0), 200.0, 600.0));

    for (int iteration = 0; iteration < iterations; ++iteration) {
        std::unordered_map<std::uint64_t, std::vector<std::size_t>> grid;
        grid.reserve(count * 2);
        for (std::size_t i = 0; i < count; ++i) {
            const long long gx = static_cast<long long>(std::floor(x[i] / cellSize));
            const long long gy = static_cast<long long>(std::floor(y[i] / cellSize));
            grid[gridKey(gx, gy)].push_back(i);
        }

        const double relaxation = iteration < 12 ? 0.42 : 0.30;
        for (std::size_t i = 0; i < count; ++i) {
            const long long gx = static_cast<long long>(std::floor(x[i] / cellSize));
            const long long gy = static_cast<long long>(std::floor(y[i] / cellSize));
            for (long long oy = -1; oy <= 1; ++oy) {
                for (long long ox = -1; ox <= 1; ++ox) {
                    const auto found = grid.find(gridKey(gx + ox, gy + oy));
                    if (found == grid.end()) continue;
                    for (std::size_t j : found->second) {
                        if (j <= i) continue;
                        double dx = x[j] - x[i];
                        double dy = y[j] - y[i];
                        double distanceSquared = dx * dx + dy * dy;
                        if (distanceSquared < 1e-12) {
                            const double angle = static_cast<double>((i * 1315423911ull + j * 2654435761ull) % 6283ull) / 1000.0;
                            dx = std::cos(angle) * 1e-3;
                            dy = std::sin(angle) * 1e-3;
                            distanceSquared = dx * dx + dy * dy;
                        }
                        const double distance = std::sqrt(distanceSquared);
                        const double minimum = (radii[i] + radii[j]) * ratio + margin;
                        if (distance >= minimum) continue;
                        const double move = (minimum - distance) * relaxation * 0.5 / distance;
                        const double pushX = dx * move;
                        const double pushY = dy * move;
                        x[i] -= pushX;
                        y[i] -= pushY;
                        x[j] += pushX;
                        y[j] += pushY;
                    }
                }
            }
        }
    }
}

} // 名前空間 VRCClassicFriendNetworkLayoutDetail の終わり。

inline void VRCClassicLayoutFriendNetwork(
    std::vector<FriendNetworkNode>& nodes,
    const std::vector<FriendNetworkEdge>& edges,
    int requestedIterations = 800,
    double spacingScale = 1.0,
    double communitySeparation = 0.0) {
    using namespace VRCClassicFriendNetworkLayoutDetail;
    const std::size_t count = nodes.size();
    if (count == 0) return;
    if (count == 1) {
        nodes[0].community = 0;
        nodes[0].x = 0.5;
        nodes[0].y = 0.5;
        return;
    }

    // VRCX に合わせたレイアウト設定。spacing は既定値 60 に対する倍率として扱い、
    // コミュニティ間隔は 0.0 ～ 3.0 の独立した値にする。
    spacingScale = clamp(spacingScale, 8.0 / 60.0, 4.0);
    communitySeparation = clamp(communitySeparation, 0.0, 3.0);

    std::vector<std::vector<std::size_t>> adjacency(count);
    std::vector<FriendNetworkEdge> validEdges;
    validEdges.reserve(edges.size());
    for (const FriendNetworkEdge& edge : edges) {
        if (edge.a >= count || edge.b >= count || edge.a == edge.b) continue;
        adjacency[edge.a].push_back(edge.b);
        adjacency[edge.b].push_back(edge.a);
        validEdges.push_back(edge);
    }

    // 色分け用の Louvain 法による、決定的な1段階のローカル移動処理。
    // 力学レイアウトとは分けておく。コミュニティ ID で
    // 初期位置を決めたり、単独ノードを円周へ押し込んだりはしない。
    std::vector<int> labels(count);
    std::vector<double> communityDegree(count, 0.0);
    std::vector<int> nodeDegree(count, 0);
    std::vector<std::size_t> communityOrder(count);
    for (std::size_t i = 0; i < count; ++i) {
        labels[i] = static_cast<int>(i);
        nodeDegree[i] = static_cast<int>(adjacency[i].size());
        communityDegree[i] = static_cast<double>(nodeDegree[i]);
        communityOrder[i] = i;
    }
    std::stable_sort(communityOrder.begin(), communityOrder.end(), [&](std::size_t a, std::size_t b) {
        const std::uint64_t ha = stableHash(nodes[a].id, a);
        const std::uint64_t hb = stableHash(nodes[b].id, b);
        return ha == hb ? a < b : ha < hb;
    });
    const double totalDegree = static_cast<double>(validEdges.size()) * 2.0;
    if (totalDegree > 0.0) {
        constexpr double resolution = 1.0;
        for (int pass = 0; pass < 32; ++pass) {
            bool changed = false;
            for (std::size_t i : communityOrder) {
                const int degree = nodeDegree[i];
                if (degree == 0) continue;
                const int oldCommunity = labels[i];
                communityDegree[static_cast<std::size_t>(oldCommunity)] -= static_cast<double>(degree);

                std::map<int, int> linksByCommunity;
                for (std::size_t neighbor : adjacency[i]) ++linksByCommunity[labels[neighbor]];
                const auto oldLinks = linksByCommunity.find(oldCommunity);
                const int oldInternalLinks = oldLinks == linksByCommunity.end() ? 0 : oldLinks->second;
                int bestCommunity = oldCommunity;
                double bestGain = static_cast<double>(oldInternalLinks) -
                    resolution * static_cast<double>(degree) *
                    communityDegree[static_cast<std::size_t>(oldCommunity)] / totalDegree;

                for (const auto& candidate : linksByCommunity) {
                    const int target = candidate.first;
                    if (target == oldCommunity) continue;
                    const double gain = static_cast<double>(candidate.second) -
                        resolution * static_cast<double>(degree) *
                        communityDegree[static_cast<std::size_t>(target)] / totalDegree;
                    if (gain > bestGain + 1e-12 ||
                        (std::fabs(gain - bestGain) <= 1e-12 && target < bestCommunity && gain > 0.0)) {
                        bestGain = gain;
                        bestCommunity = target;
                    }
                }
                labels[i] = bestCommunity;
                communityDegree[static_cast<std::size_t>(bestCommunity)] += static_cast<double>(degree);
                changed = changed || bestCommunity != oldCommunity;
            }
            if (!changed) break;
        }
    }

    std::map<int, int> compact;
    std::vector<std::vector<std::size_t>> communities;
    for (std::size_t i = 0; i < count; ++i) {
        auto it = compact.find(labels[i]);
        if (it == compact.end()) {
            const int id = static_cast<int>(communities.size());
            it = compact.emplace(labels[i], id).first;
            communities.emplace_back();
        }
        nodes[i].community = it->second;
        communities[static_cast<std::size_t>(it->second)].push_back(i);
    }

    // 決定的な疑似乱数で円盤状に初期配置する。コミュニティごとに円形へ固めず、
    // 連結成分も単独ノードも同じ空間から始める。
    std::vector<double> x(count), y(count), mass(count), radii(count);
    const double initialRadius = (std::max)(8.0, std::sqrt(static_cast<double>(count)) * 2.8 * std::sqrt(spacingScale));
    constexpr double goldenAngle = 2.39996322972865332;
    for (std::size_t i = 0; i < count; ++i) {
        const std::uint64_t hash = stableHash(nodes[i].id, i);
        const double angleJitter = static_cast<double>(hash & 0xffffu) / 65535.0 * 6.283185307179586;
        const double radialSample = static_cast<double>((hash >> 32) & 0xffffffffu) / 4294967295.0;
        const double angle = static_cast<double>(i) * goldenAngle + angleJitter;
        const double radius = initialRadius * std::sqrt(radialSample);
        x[i] = std::cos(angle) * radius;
        y[i] = std::sin(angle) * radius;
        const int degree = (std::max)(0, nodes[i].degree);
        // ノードの重みは ForceAtlas2 と同じ 1 + degree。
        // 単独ユーザーも反発力と重力の計算に含め、
        // 専用の円や不自然な中心引力を与えない。
        mass[i] = 1.0 + static_cast<double>(degree);
        radii[i] = 1.0 + 0.18 * std::sqrt(static_cast<double>(degree));
    }

    const int iterations = static_cast<int>(clamp(static_cast<double>(requestedIterations), 300.0, 1500.0));
    const double vrcxSpacing = 60.0 * spacingScale;
    const double spacingT = clamp((vrcxSpacing - 8.0) / (240.0 - 8.0), 0.0, 1.0);
    const double scalingRatio = vrcxSpacing;
    const double gravityStrength = 1.6 + (0.6 - 1.6) * spacingT;
    const double noverlapRatio = 1.05 + (1.35 - 1.05) * spacingT;
    const double noverlapMargin = 1.0 + (8.0 - 1.0) * spacingT;
    const double thetaSquared = 0.8 * 0.8;
    std::vector<double> forceX(count), forceY(count);
    std::vector<std::size_t> allIndices(count);
    for (std::size_t i = 0; i < count; ++i) allIndices[i] = i;

    // 850 ノードを超えても反発計算が重くなりすぎないよう、Barnes-Hut 近似を使う。
    for (int iteration = 0; iteration < iterations; ++iteration) {
        double minX = x[0], maxX = x[0], minY = y[0], maxY = y[0];
        for (std::size_t i = 1; i < count; ++i) {
            minX = (std::min)(minX, x[i]); maxX = (std::max)(maxX, x[i]);
            minY = (std::min)(minY, y[i]); maxY = (std::max)(maxY, y[i]);
        }
        const double half = (std::max)(1.0, (std::max)(maxX - minX, maxY - minY) * 0.500001);
        std::vector<QuadCell> tree;
        tree.reserve(count * 2);
        const int root = buildQuadTree(tree, allIndices, x, y, mass,
            (minX + maxX) * 0.5, (minY + maxY) * 0.5, half, 0);

        std::fill(forceX.begin(), forceX.end(), 0.0);
        std::fill(forceY.begin(), forceY.end(), 0.0);
        for (std::size_t i = 0; i < count; ++i) {
            accumulateRepulsion(tree, root, i, x[i], y[i], mass[i], x, y, mass,
                                scalingRatio, thetaSquared, forceX[i], forceY[i]);
            const double distanceToCenter = std::sqrt(x[i] * x[i] + y[i] * y[i]) + 1e-6;
            const double gravity = gravityStrength * mass[i];
            forceX[i] -= (x[i] / distanceToCenter) * gravity;
            forceY[i] -= (y[i] / distanceToCenter) * gravity;
        }

        // 実際の相互フレンド関係に沿って、線形の引力をかける。ForceAtlas2 と同じ考え方。
        for (const FriendNetworkEdge& edge : validEdges) {
            const double dx = x[edge.b] - x[edge.a];
            const double dy = y[edge.b] - y[edge.a];
            // この実装では ForceAtlas2 の適応速度制御を使わず、
            // 1回ごとの移動量に上限を設けている。その分だけ
            // 辺の引力を調整し、クラスターのまとまりを保つ。
            const double attraction = 4.0;
            forceX[edge.a] += dx * attraction;
            forceY[edge.a] += dy * attraction;
            forceX[edge.b] -= dx * attraction;
            forceY[edge.b] -= dy * attraction;
        }

        const double progress = static_cast<double>(iteration) / static_cast<double>(iterations);
        const double maxStep = 0.72 * (1.0 - progress) + 0.09;
        for (std::size_t i = 0; i < count; ++i) {
            const double magnitude = std::sqrt(forceX[i] * forceX[i] + forceY[i] * forceY[i]);
            if (magnitude > 1e-9) {
                const double step = (std::min)(maxStep, magnitude / (1.0 + mass[i] * 0.15));
                x[i] += forceX[i] / magnitude * step;
                y[i] += forceY[i] / magnitude * step;
            }
        }
    }

    // コミュニティ間隔の調整は、複数ノードが属するコミュニティの重心だけに適用する。
    // 単独ノードだけのコミュニティは対象外。
    if (communitySeparation > 0.001) {
        double globalX = 0.0, globalY = 0.0;
        std::size_t groupedNodes = 0;
        for (const auto& community : communities) {
            if (community.size() < 2) continue;
            for (std::size_t index : community) {
                globalX += x[index]; globalY += y[index]; ++groupedNodes;
            }
        }
        if (groupedNodes > 0) {
            globalX /= static_cast<double>(groupedNodes);
            globalY /= static_cast<double>(groupedNodes);
            const double pushScale = communitySeparation * 0.11;
            for (const auto& community : communities) {
                if (community.size() < 2) continue;
                double cx = 0.0, cy = 0.0;
                for (std::size_t index : community) { cx += x[index]; cy += y[index]; }
                cx /= static_cast<double>(community.size());
                cy /= static_cast<double>(community.size());
                const double dx = cx - globalX, dy = cy - globalY;
                const double distance = std::sqrt(dx * dx + dy * dy) + 1e-6;
                const double relativeGroupSize = std::sqrt(static_cast<double>(community.size()) / static_cast<double>(count));
                const double push = pushScale * initialRadius * 0.75 * relativeGroupSize;
                for (std::size_t index : community) {
                    x[index] += dx / distance * push;
                    y[index] += dy / distance * push;
                }
            }
        }
    }

    // Noverlap 風の衝突解消。全ノードの組み合わせを調べる O(n^2) 方式ではなく、
    // 空間グリッドで近くにいるノードだけを調べる。単独ノードも同じ扱いにする。
    runNoverlap(x, y, radii, noverlapRatio, noverlapMargin);

    double minX = x[0], maxX = x[0], minY = y[0], maxY = y[0];
    for (std::size_t i = 1; i < count; ++i) {
        minX = (std::min)(minX, x[i]); maxX = (std::max)(maxX, x[i]);
        minY = (std::min)(minY, y[i]); maxY = (std::max)(maxY, y[i]);
    }
    const double spanX = (std::max)(1e-6, maxX - minX);
    const double spanY = (std::max)(1e-6, maxY - minY);
    for (std::size_t i = 0; i < count; ++i) {
        nodes[i].x = 0.07 + ((x[i] - minX) / spanX) * 0.86;
        nodes[i].y = 0.07 + ((y[i] - minY) / spanY) * 0.86;
    }
}
