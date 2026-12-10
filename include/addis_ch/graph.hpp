#pragma once

#include <vector>

#include "addis_ch/types.hpp"

namespace addis_ch {

/**
 * A directed weighted graph stored in compressed sparse-row (CSR) form.
 *
 * Once finalized, each outgoing adjacency range is contiguous in `head` and
 * `weight`. This lets a routing scan stream through memory instead of chasing
 * per-node allocations. `first_out` has one sentinel entry, so the range for
 * node v is [first_out[v], first_out[v + 1]).
 */
class Graph {
public:
    // These parallel, structure-of-arrays vectors are intentionally public for
    // hot query loops. Keeping destination and weight in separate contiguous
    // arrays avoids object padding and enables sequential scans of either field.
    std::vector<EdgeId> first_out;
    std::vector<NodeId> head;
    std::vector<Weight> weight;

    // Optional WGS84 coordinates, indexed by NodeId. Both vectors are either
    // empty or contain exactly node_count() entries after finalize().
    std::vector<double> latitude;
    std::vector<double> longitude;

    // Incoming graph in identical CSR layout, used by backward searches.
    std::vector<EdgeId> first_out_rev;
    std::vector<NodeId> head_rev;
    std::vector<Weight> weight_rev;

    /** Creates a graph with `node_count` nodes, including isolated nodes. */
    explicit Graph(NodeId node_count = 0) noexcept;

    /** Returns the number of nodes. Valid before and after finalization. */
    [[nodiscard]] NodeId node_count() const noexcept;

    /** Returns the number of forward edges after finalization. */
    [[nodiscard]] EdgeId edge_count() const noexcept;

    /**
     * Stages one directed edge for CSR construction.
     *
     * May only be called before finalize(). Nodes are grown automatically to
     * include both endpoints, which is convenient for topology-only imports.
     */
    void add_edge(NodeId from, NodeId to, Weight w);

    /** Stages both directions of an edge, for bidirectional road imports. */
    void add_undirected_edge(NodeId a, NodeId b, Weight w);

    /**
     * Converts the temporary flat edge list into forward CSR and releases it.
     * Calling this twice is harmless. Coordinate arrays, when supplied, must
     * match the final node count.
     */
    void finalize();

    /**
     * Builds incoming CSR from finalized forward CSR.
     *
     * The routine is linear in nodes plus edges and does not keep an adjacency
     * list: degree counts and write cursors are contiguous temporary arrays.
     */
    void build_reverse();

private:
    struct PendingEdge {
        NodeId from;
        NodeId to;
        Weight value;
    };

    std::vector<PendingEdge> pending_edges_;
    NodeId node_count_ = 0;
    bool finalized_ = false;
};

}  // namespace addis_ch
