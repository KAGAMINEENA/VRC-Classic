#pragma once

#include "VRCClassicFriendNetwork.h"
#include <cstddef>
#include <vector>

// 選択したノードと、そのすぐ隣（1ホップ）のノードを返す。
// 辺の接続先が不正なら無視する。作成途中のグラフでも安全に扱えるように。
inline std::vector<std::size_t> VRCClassicBuildFriendNetworkNeighborhood(
    std::size_t root, std::size_t nodeCount, const std::vector<FriendNetworkEdge>& edges) {
    if (root >= nodeCount) return {};
    std::vector<unsigned char> included(nodeCount, 0);
    included[root] = 1;
    for (const FriendNetworkEdge& edge : edges) {
        if (edge.a >= nodeCount || edge.b >= nodeCount) continue;
        if (edge.a == root) included[edge.b] = 1;
        if (edge.b == root) included[edge.a] = 1;
    }
    std::vector<std::size_t> result;
    result.reserve(nodeCount);
    for (std::size_t i = 0; i < included.size(); ++i)
        if (included[i]) result.push_back(i);
    return result;
}

inline bool VRCClassicFriendNetworkEdgeTouchesRoot(
    std::size_t root, const FriendNetworkEdge& edge) {
    return edge.a == root || edge.b == root;
}
