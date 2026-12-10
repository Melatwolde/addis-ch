#include "addis_ch/astar.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace addis_ch {
namespace {

constexpr NodeId INVALID_NODE = std::numeric_limits<NodeId>::max();
constexpr double EARTH_RADIUS_METRES = 6'371'000.0;
constexpr double DEGREES_TO_RADIANS = 0.01745329251994329576923690768489;

struct HeapEntry {
    Weight estimated_total;
    Weight distance;
    NodeId node;
};

struct GreaterEstimatedTotal {
    [[nodiscard]] bool operator()(const HeapEntry& lhs, const HeapEntry& rhs) const noexcept {
        return lhs.estimated_total > rhs.estimated_total;
    }
};

using MinHeap = std::priority_queue<HeapEntry, std::vector<HeapEntry>, GreaterEstimatedTotal>;

void validate_node(const Graph& graph, NodeId node) {
    if (node >= graph.node_count()) {
        throw std::out_of_range("query node is outside the graph");
    }
}

void require_coordinates(const Graph& graph) {
    if (graph.latitude.size() != graph.node_count() || graph.longitude.size() != graph.node_count()) {
        throw std::invalid_argument("astar requires coordinates for every graph node");
    }
    for (NodeId node = 0; node < graph.node_count(); ++node) {
        if (!std::isfinite(graph.latitude[node]) || !std::isfinite(graph.longitude[node])) {
            throw std::invalid_argument("astar requires finite coordinates");
        }
    }
}

[[nodiscard]] double geographic_distance_metres(const Graph& graph, NodeId a, NodeId b) noexcept {
    const double latitude_a = graph.latitude[a] * DEGREES_TO_RADIANS;
    const double latitude_b = graph.latitude[b] * DEGREES_TO_RADIANS;
    const double delta_latitude = latitude_b - latitude_a;
    const double delta_longitude = (graph.longitude[b] - graph.longitude[a]) * DEGREES_TO_RADIANS;
    const double sin_latitude = std::sin(delta_latitude * 0.5);
    const double sin_longitude = std::sin(delta_longitude * 0.5);
    const double haversine = sin_latitude * sin_latitude +
                             std::cos(latitude_a) * std::cos(latitude_b) * sin_longitude * sin_longitude;
    return 2.0 * EARTH_RADIUS_METRES * std::asin(std::sqrt(std::min(1.0, haversine)));
}

[[nodiscard]] double lower_bound_per_metre(const Graph& graph) noexcept {
    double scale = std::numeric_limits<double>::infinity();
    for (NodeId source = 0; source < graph.node_count(); ++source) {
        for (EdgeId edge = graph.first_out[source]; edge < graph.first_out[source + 1U]; ++edge) {
            const double metres = geographic_distance_metres(graph, source, graph.head[edge]);
            if (metres > 0.0) {
                scale = std::min(scale, static_cast<double>(graph.weight[edge]) / metres);
            }
        }
    }
    return std::isfinite(scale) ? scale : 0.0;
}

[[nodiscard]] Weight heuristic(const Graph& graph, NodeId node, NodeId target, double scale) noexcept {
    const double estimate = std::floor(geographic_distance_metres(graph, node, target) * scale);
    if (estimate <= 0.0) {
        return 0;
    }
    return estimate >= static_cast<double>(INF) ? INF : static_cast<Weight>(estimate);
}

[[nodiscard]] bool can_relax(Weight base, Weight edge_weight) noexcept {
    return base < INF && edge_weight < INF && edge_weight < INF - base;
}

}  // namespace

AStarContext::AStarContext(const Graph& graph) : graph_(&graph), lower_bound_per_metre_(0.0) {
    require_coordinates(graph);
    lower_bound_per_metre_ = lower_bound_per_metre(graph);
}

AStarResult astar(const AStarContext& context, NodeId source, NodeId target) {
    const Graph& g = context.graph();
    validate_node(g, source);
    validate_node(g, target);
    if (source == target) {
        return {0, {source}, 1};
    }

    const double scale = context.lower_bound_per_metre_;
    const std::size_t count = g.node_count();
    std::vector<Weight> distance(count, INF);
    std::vector<NodeId> parent(count, INVALID_NODE);
    std::vector<HeapEntry> storage;
    storage.reserve(static_cast<std::size_t>(g.edge_count()) + 1U);
    MinHeap heap(GreaterEstimatedTotal{}, std::move(storage));
    distance[source] = 0;
    parent[source] = source;
    heap.push({heuristic(g, source, target, scale), 0, source});

    std::size_t settled_nodes = 0;
    while (!heap.empty()) {
        const HeapEntry current = heap.top();
        heap.pop();
        if (current.distance != distance[current.node]) {
            continue;
        }
        ++settled_nodes;
        if (current.node == target) {
            std::vector<NodeId> path;
            for (NodeId node = target;; node = parent[node]) {
                path.push_back(node);
                if (node == source) {
                    break;
                }
            }
            std::reverse(path.begin(), path.end());
            return {current.distance, std::move(path), settled_nodes};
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
                const Weight estimate = heuristic(g, next, target, scale);
                if (estimate < INF - candidate) {
                    heap.push({static_cast<Weight>(candidate + estimate), candidate, next});
                }
            }
        }
    }
    return {INF, {}, settled_nodes};
}

AStarResult astar(const Graph& g, NodeId source, NodeId target) {
    return astar(AStarContext(g), source, target);
}

}  // namespace addis_ch
