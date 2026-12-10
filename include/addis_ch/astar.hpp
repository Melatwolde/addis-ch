#pragma once

#include <cstddef>
#include <vector>

#include "addis_ch/graph.hpp"

namespace addis_ch {

struct AStarResult;

/**
 * Immutable A* preprocessing shared by many queries on one unchanged graph.
 *
 * Construct this once outside a query batch. It scans the CSR once to derive
 * the admissible geographic scale, avoiding an O(edge_count) cost per query.
 */
class AStarContext {
public:
    explicit AStarContext(const Graph& graph);

    [[nodiscard]] const Graph& graph() const noexcept { return *graph_; }

private:
    const Graph* graph_;
    double lower_bound_per_metre_;

    friend AStarResult astar(const AStarContext& context, NodeId source, NodeId target);
};

/** Result of an exact point-to-point A* query. */
struct AStarResult {
    Weight distance = INF;
    std::vector<NodeId> path;
    std::size_t settled_nodes = 0;

    [[nodiscard]] bool reachable() const noexcept { return distance != INF; }
};

/**
 * Computes an exact shortest route using a geographic lower-bound heuristic.
 *
 * Coordinates must be present for every node. The heuristic is calibrated from
 * the graph's smallest edge-weight-per-geographic-metre ratio, so it remains
 * admissible for both distance and travel-time weights. If no positive spatial
 * lower bound exists, A* safely degenerates to Dijkstra.
 */
[[nodiscard]] AStarResult astar(const AStarContext& context, NodeId source, NodeId target);

/** Convenience overload for a single query; use AStarContext for query batches. */
[[nodiscard]] AStarResult astar(const Graph& g, NodeId source, NodeId target);

}  // namespace addis_ch
