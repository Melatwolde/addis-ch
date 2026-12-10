#include "addis_ch/dijkstra.hpp"

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace addis_ch {

namespace {

constexpr NodeId INVALID_NODE = std::numeric_limits<NodeId>::max();

struct HeapEntry {
    Weight distance;
    NodeId node;
};

struct GreaterDistance {
    [[nodiscard]] bool operator()(const HeapEntry& lhs, const HeapEntry& rhs) const noexcept {
        return lhs.distance > rhs.distance;
    }
};

// The alias isolates the queue implementation. A decrease-key heap can replace
// it later without changing the routing API or the CSR traversal below.
using MinHeap = std::priority_queue<HeapEntry, std::vector<HeapEntry>, GreaterDistance>;

[[nodiscard]] MinHeap make_heap(const Graph& graph) {
    std::vector<HeapEntry> storage;
    // Each successful relaxation contributes one entry. Reserving the maximum
    // number of such relaxations prevents vector growth during the hot scan.
    storage.reserve(static_cast<std::size_t>(graph.edge_count()) + 1U);
    return MinHeap(GreaterDistance{}, std::move(storage));
}

void validate_node(const Graph& graph, NodeId node) {
    if (node >= graph.node_count()) {
        throw std::out_of_range("query node is outside the graph");
    }
}

[[nodiscard]] bool can_relax(Weight base, Weight edge_weight) noexcept {
    // INF is a sentinel, not a valid finite distance. This check also avoids
    // unsigned arithmetic overflow for untrusted imported weights.
    return base < INF && edge_weight < INF && edge_weight < INF - base;
}

[[nodiscard]] Weight min_valid_key(MinHeap& heap, const std::vector<Weight>& dist) {
    while (!heap.empty() && heap.top().distance != dist[heap.top().node]) {
        heap.pop();  // Lazy decrease-key: stale entries never reach a scan.
    }
    return heap.empty() ? INF : heap.top().distance;
}

void require_reverse_csr(const Graph& graph) {
    const std::size_t expected_offsets = static_cast<std::size_t>(graph.node_count()) + 1U;
    if (graph.first_out_rev.size() != expected_offsets || graph.head_rev.size() != graph.head.size() ||
        graph.weight_rev.size() != graph.weight.size()) {
        throw std::invalid_argument("bidirectional_dijkstra requires Graph::build_reverse");
    }
}

[[nodiscard]] std::vector<NodeId> reconstruct_bidirectional_path(
    NodeId source, NodeId target, NodeId meeting, const std::vector<NodeId>& parent_forward,
    const std::vector<NodeId>& parent_backward) {
    std::vector<NodeId> path;
    for (NodeId node = meeting;; node = parent_forward[node]) {
        path.push_back(node);
        if (node == source) {
            break;
        }
    }
    std::reverse(path.begin(), path.end());

    // A backward parent is the next node on the original directed path: the
    // reverse traversal of original edge u->v stores parent_backward[u] = v.
    for (NodeId node = meeting; node != target; node = parent_backward[node]) {
        path.push_back(parent_backward[node]);
    }
    return path;
}

[[nodiscard]] std::vector<NodeId> reconstruct_parent_path(NodeId source, NodeId target,
                                                           const std::vector<NodeId>& parent) {
    std::vector<NodeId> path;
    for (NodeId node = target;; node = parent[node]) {
        path.push_back(node);
        if (node == source) {
            break;
        }
    }
    std::reverse(path.begin(), path.end());
    return path;
}

}  // namespace

Weight DijkstraResult::distance_to(NodeId t) const {
    if (t >= dist.size()) {
        throw std::out_of_range("query node is outside the result");
    }
    return dist[t];
}

std::vector<NodeId> DijkstraResult::path_to(NodeId t) const {
    if (t >= dist.size() || parent.size() != dist.size()) {
        throw std::out_of_range("query node is outside the result");
    }
    if (dist[t] == INF) {
        return {};
    }

    std::vector<NodeId> path;
    // Strict relaxations assign each parent before its child is queued. Thus
    // parent links move toward an earlier discovery even with zero-weight edges.
    for (NodeId node = t;; node = parent[node]) {
        if (node == INVALID_NODE) {
            throw std::logic_error("finite Dijkstra distance has no parent");
        }
        path.push_back(node);
        if (parent[node] == node) {
            break;
        }
    }
    std::reverse(path.begin(), path.end());
    return path;
}

DijkstraResult dijkstra(const Graph& g, NodeId source) {
    validate_node(g, source);
    const std::size_t count = g.node_count();
    DijkstraResult result{std::vector<Weight>(count, INF), std::vector<NodeId>(count, INVALID_NODE)};
    MinHeap heap = make_heap(g);
    result.dist[source] = 0;
    result.parent[source] = source;
    heap.push({0, source});

    while (min_valid_key(heap, result.dist) != INF) {
        const HeapEntry current = heap.top();
        heap.pop();
        ++result.settled_nodes;
        for (EdgeId edge = g.first_out[current.node]; edge < g.first_out[current.node + 1U]; ++edge) {
            const Weight edge_weight = g.weight[edge];
            if (!can_relax(current.distance, edge_weight)) {
                continue;
            }
            const NodeId next = g.head[edge];
            const Weight candidate = static_cast<Weight>(current.distance + edge_weight);
            if (candidate < result.dist[next]) {
                result.dist[next] = candidate;
                result.parent[next] = current.node;
                heap.push({candidate, next});
            }
        }
    }
    return result;
}

DijkstraQueryResult dijkstra_to_target(const Graph& g, NodeId source, NodeId target) {
    validate_node(g, source);
    validate_node(g, target);
    if (source == target) {
        return {0, {source}, 1};
    }

    const std::size_t count = g.node_count();
    std::vector<Weight> distance(count, INF);
    std::vector<NodeId> parent(count, INVALID_NODE);
    MinHeap heap = make_heap(g);
    distance[source] = 0;
    parent[source] = source;
    heap.push({0, source});

    std::size_t settled_nodes = 0;
    while (min_valid_key(heap, distance) != INF) {
        const HeapEntry current = heap.top();
        heap.pop();
        ++settled_nodes;
        if (current.node == target) {
            return {current.distance, reconstruct_parent_path(source, target, parent), settled_nodes};
        }
        for (EdgeId edge = g.first_out[current.node]; edge < g.first_out[current.node + 1U]; ++edge) {
            if (!can_relax(current.distance, g.weight[edge])) {
                continue;
            }
            const NodeId next = g.head[edge];
            const Weight candidate = static_cast<Weight>(current.distance + g.weight[edge]);
            if (candidate < distance[next]) {
                distance[next] = candidate;
                parent[next] = current.node;
                heap.push({candidate, next});
            }
        }
    }
    return {INF, {}, settled_nodes};
}

BidirectionalDijkstraResult bidirectional_dijkstra(const Graph& g, NodeId source, NodeId target) {
    validate_node(g, source);
    validate_node(g, target);
    require_reverse_csr(g);
    if (source == target) {
        return {0, {source}, 1};
    }

    const std::size_t count = g.node_count();
    std::vector<Weight> distance_forward(count, INF);
    std::vector<Weight> distance_backward(count, INF);
    std::vector<NodeId> parent_forward(count, INVALID_NODE);
    std::vector<NodeId> parent_backward(count, INVALID_NODE);
    MinHeap forward = make_heap(g);
    MinHeap backward = make_heap(g);
    distance_forward[source] = 0;
    distance_backward[target] = 0;
    parent_forward[source] = source;
    parent_backward[target] = target;
    forward.push({0, source});
    backward.push({0, target});

    Weight best = INF;
    NodeId meeting = INVALID_NODE;
    std::size_t settled_nodes = 0;
    while (true) {
        const Weight forward_key = min_valid_key(forward, distance_forward);
        const Weight backward_key = min_valid_key(backward, distance_backward);
        if (forward_key == INF || backward_key == INF) {
            break;
        }
        // Each queue minimum is a lower bound on any yet-unsettled prefix in
        // that direction. Once their sum cannot beat `best`, every unexamined
        // source-to-target route is at least `best`, so the current route is
        // provably optimal and both searches can stop early.
        if (best != INF &&
            (backward_key >= best || forward_key >= best - backward_key)) {
            break;
        }

        const bool expand_forward = forward_key <= backward_key;
        MinHeap& heap = expand_forward ? forward : backward;
        std::vector<Weight>& own_distance = expand_forward ? distance_forward : distance_backward;
        const std::vector<Weight>& other_distance =
            expand_forward ? distance_backward : distance_forward;
        std::vector<NodeId>& own_parent = expand_forward ? parent_forward : parent_backward;
        const std::vector<EdgeId>& offsets = expand_forward ? g.first_out : g.first_out_rev;
        const std::vector<NodeId>& heads = expand_forward ? g.head : g.head_rev;
        const std::vector<Weight>& weights = expand_forward ? g.weight : g.weight_rev;

        const HeapEntry current = heap.top();
        heap.pop();
        ++settled_nodes;
        if (other_distance[current.node] != INF &&
            current.distance < INF - other_distance[current.node]) {
            const Weight candidate = static_cast<Weight>(current.distance + other_distance[current.node]);
            if (candidate < best) {
                best = candidate;
                meeting = current.node;
            }
        }
        for (EdgeId edge = offsets[current.node]; edge < offsets[current.node + 1U]; ++edge) {
            const Weight edge_weight = weights[edge];
            if (!can_relax(current.distance, edge_weight)) {
                continue;
            }
            const NodeId next = heads[edge];
            const Weight candidate = static_cast<Weight>(current.distance + edge_weight);
            if (candidate < own_distance[next]) {
                own_distance[next] = candidate;
                own_parent[next] = current.node;
                heap.push({candidate, next});
                // Tentative labels already describe real paths. Joining either
                // pair gives an upper bound immediately; this often finds a
                // route well before both searches settle the meeting vertex.
                if (other_distance[next] != INF && candidate < INF - other_distance[next]) {
                    const Weight joined = static_cast<Weight>(candidate + other_distance[next]);
                    if (joined < best) {
                        best = joined;
                        meeting = next;
                    }
                }
            }
        }
    }

    if (best == INF) {
        return {};
    }
    return {best, reconstruct_bidirectional_path(source, target, meeting, parent_forward, parent_backward),
            settled_nodes};
}

}  // namespace addis_ch
