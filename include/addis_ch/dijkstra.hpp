#pragma once

#include <cstddef>
#include <vector>

#include "addis_ch/graph.hpp"

namespace addis_ch {

/** Result of a one-to-all Dijkstra query. */
struct DijkstraResult {
    // Both arrays are indexed by NodeId. `parent[source] == source`; an
    // unreachable node has distance INF and no usable parent.
    std::vector<Weight> dist;
    std::vector<NodeId> parent;
    std::size_t settled_nodes = 0;

    /** Returns the shortest distance to t, or INF when t is unreachable. */
    [[nodiscard]] Weight distance_to(NodeId t) const;

    /** Returns source-to-t nodes, or an empty vector when t is unreachable. */
    [[nodiscard]] std::vector<NodeId> path_to(NodeId t) const;
};

/**
 * Computes shortest paths from source to every graph node.
 *
 * The input graph must have been finalized. Edge weights are non-negative;
 * paths whose representable cost reaches INF are deliberately reported as
 * unreachable, preserving INF as the sole sentinel value.
 */
[[nodiscard]] DijkstraResult dijkstra(const Graph& g, NodeId source);

/** Result of a target-directed classic Dijkstra query. */
struct DijkstraQueryResult {
    Weight distance = INF;
    std::vector<NodeId> path;
    std::size_t settled_nodes = 0;

    [[nodiscard]] bool reachable() const noexcept { return distance != INF; }
};

/**
 * Computes one source-to-target route with classic Dijkstra.
 *
 * This is the fair point-to-point baseline for benchmarks: it stops when the
 * target is settled, whereas dijkstra() intentionally computes all distances.
 */
[[nodiscard]] DijkstraQueryResult dijkstra_to_target(const Graph& g, NodeId source,
                                                      NodeId target);

/** Result of a point-to-point bidirectional Dijkstra query. */
struct BidirectionalDijkstraResult {
    Weight distance = INF;
    std::vector<NodeId> path;
    std::size_t settled_nodes = 0;

    /** True exactly when target is reachable from source. */
    [[nodiscard]] bool reachable() const noexcept { return distance != INF; }
};

/**
 * Computes a shortest source-to-target route using forward and reverse CSR.
 *
 * `g.build_reverse()` must have been called after finalization. The returned
 * path includes both endpoints; unreachable queries return INF and an empty
 * path. This point-to-point routine stops once neither search frontier can
 * improve the best complete route, unlike the one-to-all oracle above.
 */
[[nodiscard]] BidirectionalDijkstraResult bidirectional_dijkstra(
    const Graph& g, NodeId source, NodeId target);

}  // namespace addis_ch
