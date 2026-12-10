#include "addis_ch/graph.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace addis_ch {

namespace {

[[nodiscard]] NodeId checked_node_count(NodeId node) {
    if (node == std::numeric_limits<NodeId>::max()) {
        throw std::length_error("NodeId maximum cannot be represented as a node count");
    }
    return static_cast<NodeId>(node + 1U);
}

[[nodiscard]] EdgeId checked_edge_count(std::size_t count) {
    if (count > std::numeric_limits<EdgeId>::max()) {
        throw std::length_error("edge count exceeds EdgeId capacity");
    }
    return static_cast<EdgeId>(count);
}

}  // namespace

Graph::Graph(NodeId node_count) noexcept : node_count_(node_count) {}

NodeId Graph::node_count() const noexcept {
    return node_count_;
}

EdgeId Graph::edge_count() const noexcept {
    return finalized_ ? static_cast<EdgeId>(head.size()) : 0;
}

void Graph::add_edge(NodeId from, NodeId to, Weight w) {
    if (finalized_) {
        throw std::logic_error("cannot add an edge after Graph::finalize");
    }
    // NodeId is also the public node-count type, so its largest value cannot
    // name a node: its required count (2^32) would not fit in NodeId.
    const NodeId required = std::max(checked_node_count(from), checked_node_count(to));
    node_count_ = std::max(node_count_, required);
    if (pending_edges_.size() == std::numeric_limits<EdgeId>::max()) {
        throw std::length_error("edge count exceeds EdgeId capacity");
    }
    pending_edges_.push_back({from, to, w});
}

void Graph::add_undirected_edge(NodeId a, NodeId b, Weight w) {
    if (finalized_) {
        throw std::logic_error("cannot add an edge after Graph::finalize");
    }
    // Validate and reserve logical capacity before the first insertion. This
    // makes the convenience operation all-or-nothing at the API boundary.
    static_cast<void>(checked_node_count(a));
    static_cast<void>(checked_node_count(b));
    if (pending_edges_.size() > std::numeric_limits<EdgeId>::max() - 2U) {
        throw std::length_error("edge count exceeds EdgeId capacity");
    }
    add_edge(a, b, w);
    add_edge(b, a, w);
}

void Graph::finalize() {
    if (finalized_) {
        return;
    }
    if ((!latitude.empty() || !longitude.empty()) &&
        (latitude.size() != node_count_ || longitude.size() != node_count_)) {
        throw std::invalid_argument("coordinate arrays must both match node count");
    }

    // first_out is the only per-node index. Counting first makes every node's
    // output range known before allocating the two tightly packed edge arrays.
    first_out.assign(static_cast<std::size_t>(node_count_) + 1U, 0);
    for (const PendingEdge& edge : pending_edges_) {
        ++first_out[static_cast<std::size_t>(edge.from) + 1U];
    }
    for (std::size_t i = 1; i < first_out.size(); ++i) {
        const std::uint64_t total = static_cast<std::uint64_t>(first_out[i]) + first_out[i - 1U];
        if (total > std::numeric_limits<EdgeId>::max()) {
            throw std::length_error("edge count exceeds EdgeId capacity");
        }
        first_out[i] = static_cast<EdgeId>(total);
    }

    const EdgeId count = checked_edge_count(pending_edges_.size());
    head.resize(count);
    weight.resize(count);
    // Cursors start at each range's first index. They are separate from
    // first_out so the finished graph remains immutable and query-friendly.
    std::vector<EdgeId> cursor(first_out.begin(), first_out.end() - 1U);
    for (const PendingEdge& edge : pending_edges_) {
        const EdgeId index = cursor[edge.from]++;
        head[index] = edge.to;
        weight[index] = edge.value;
    }
    pending_edges_.clear();
    pending_edges_.shrink_to_fit();
    finalized_ = true;
}

void Graph::build_reverse() {
    if (!finalized_) {
        throw std::logic_error("Graph::build_reverse requires Graph::finalize");
    }
    first_out_rev.assign(static_cast<std::size_t>(node_count_) + 1U, 0);
    for (const NodeId destination : head) {
        ++first_out_rev[static_cast<std::size_t>(destination) + 1U];
    }
    for (std::size_t i = 1; i < first_out_rev.size(); ++i) {
        const std::uint64_t total = static_cast<std::uint64_t>(first_out_rev[i]) + first_out_rev[i - 1U];
        if (total > std::numeric_limits<EdgeId>::max()) {
            throw std::length_error("reverse edge count exceeds EdgeId capacity");
        }
        first_out_rev[i] = static_cast<EdgeId>(total);
    }

    head_rev.resize(head.size());
    weight_rev.resize(weight.size());
    std::vector<EdgeId> cursor(first_out_rev.begin(), first_out_rev.end() - 1U);
    // Scanning forward CSR is sequential; source changes only at first_out
    // boundaries, so retain it as a simple index rather than extra edge data.
    for (NodeId source = 0; source < node_count_; ++source) {
        for (EdgeId edge = first_out[source]; edge < first_out[source + 1U]; ++edge) {
            const EdgeId index = cursor[head[edge]]++;
            head_rev[index] = source;
            weight_rev[index] = weight[edge];
        }
    }
}

}  // namespace addis_ch
