#pragma once

#include <cstddef>
#include <vector>

#include "addis_ch/graph.hpp"

namespace addis_ch {

/** Controls classic contraction-hierarchy preprocessing. */
struct ContractionHierarchyOptions {
    // A permutation in contraction order (least important first). An empty
    // vector selects the built-in edge-difference ordering.
    std::vector<NodeId> order;

    // Zero performs an exact witness search. A positive cap can deliberately
    // stop a witness search early; that only creates extra valid shortcuts,
    // never changes distances, and is useful for preprocessing trade-offs.
    std::size_t witness_max_settled = 0;
};

/** Result of a rank-restricted CH point-to-point query. */
struct ContractionHierarchyResult {
    Weight distance = INF;
    std::size_t settled_nodes = 0;

    [[nodiscard]] bool reachable() const noexcept { return distance != INF; }
};

/**
 * A static Contraction Hierarchy for non-negative directed graphs.
 *
 * Preprocessing uses temporary adjacency lists because contraction mutates the
 * active graph. Queries use only the compact CSR members below: forward search
 * streams edges to higher-ranked nodes, while backward search streams reversed
 * edges whose original direction descends from higher rank.
 */
class ContractionHierarchies {
public:
    /** Builds a hierarchy from a finalized CSR graph. */
    [[nodiscard]] static ContractionHierarchies build(
        const Graph& graph, const ContractionHierarchyOptions& options = {});

    /** Executes an exact upward-only bidirectional CH query. */
    [[nodiscard]] ContractionHierarchyResult query(NodeId source, NodeId target) const;

    [[nodiscard]] NodeId node_count() const noexcept { return node_count_; }
    [[nodiscard]] const std::vector<NodeId>& rank() const noexcept { return rank_; }

    // Public, contiguous query data enables low-overhead profiling and later
    // CH customization experiments without pointer-rich adjacency objects.
    std::vector<EdgeId> upward_first_out;
    std::vector<NodeId> upward_head;
    std::vector<Weight> upward_weight;
    std::vector<EdgeId> reverse_upward_first_out;
    std::vector<NodeId> reverse_upward_head;
    std::vector<Weight> reverse_upward_weight;

private:
    NodeId node_count_ = 0;
    std::vector<NodeId> rank_;
};

}  // namespace addis_ch
