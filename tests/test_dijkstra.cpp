#include <gtest/gtest.h>

#include <algorithm>
#include <random>
#include <vector>

#include "addis_ch/dijkstra.hpp"

namespace addis_ch {
namespace {

[[nodiscard]] Weight path_cost(const Graph& graph, const std::vector<NodeId>& path) {
    if (path.empty()) {
        return INF;
    }
    Weight cost = 0;
    for (std::size_t i = 1; i < path.size(); ++i) {
        Weight edge_cost = INF;
        for (EdgeId edge = graph.first_out[path[i - 1U]];
             edge < graph.first_out[path[i - 1U] + 1U]; ++edge) {
            if (graph.head[edge] == path[i]) {
                edge_cost = std::min(edge_cost, graph.weight[edge]);
            }
        }
        if (edge_cost == INF || edge_cost >= INF - cost) {
            return INF;
        }
        cost = static_cast<Weight>(cost + edge_cost);
    }
    return cost;
}

TEST(DijkstraTest, FindsKnownShortestPathAndReconstructsIt) {
    Graph graph(6);
    graph.add_edge(0, 1, 7);
    graph.add_edge(0, 2, 2);
    graph.add_edge(2, 1, 1);
    graph.add_edge(1, 3, 2);
    graph.add_edge(2, 3, 10);
    graph.add_edge(3, 4, 3);
    graph.finalize();
    graph.build_reverse();

    const DijkstraResult all = dijkstra(graph, 0);
    EXPECT_EQ(all.distance_to(4), 8U);
    EXPECT_EQ(all.path_to(4), (std::vector<NodeId>{0, 2, 1, 3, 4}));
    EXPECT_EQ(all.distance_to(5), INF);
    EXPECT_TRUE(all.path_to(5).empty());

    const BidirectionalDijkstraResult point = bidirectional_dijkstra(graph, 0, 4);
    EXPECT_TRUE(point.reachable());
    EXPECT_EQ(point.distance, 8U);
    EXPECT_EQ(point.path, (std::vector<NodeId>{0, 2, 1, 3, 4}));
    EXPECT_EQ(path_cost(graph, point.path), point.distance);
}

TEST(DijkstraTest, ReportsUnreachableTarget) {
    Graph graph(3);
    graph.add_edge(0, 1, 4);
    graph.finalize();
    graph.build_reverse();

    EXPECT_EQ(dijkstra(graph, 0).distance_to(2), INF);
    const BidirectionalDijkstraResult result = bidirectional_dijkstra(graph, 0, 2);
    EXPECT_FALSE(result.reachable());
    EXPECT_EQ(result.distance, INF);
    EXPECT_TRUE(result.path.empty());
}

TEST(DijkstraTest, BidirectionalMatchesOneToAllOnRandomDirectedGraphs) {
    std::mt19937 random(0xA4415U);
    std::bernoulli_distribution has_edge(0.24);
    std::uniform_int_distribution<Weight> edge_weight(1, 50);

    for (int graph_number = 0; graph_number < 30; ++graph_number) {
        constexpr NodeId node_count = 12;
        Graph graph(node_count);
        for (NodeId from = 0; from < node_count; ++from) {
            for (NodeId to = 0; to < node_count; ++to) {
                if (from != to && has_edge(random)) {
                    graph.add_edge(from, to, edge_weight(random));
                }
            }
        }
        graph.finalize();
        graph.build_reverse();

        for (NodeId source = 0; source < node_count; ++source) {
            const DijkstraResult oracle = dijkstra(graph, source);
            for (NodeId target = 0; target < node_count; ++target) {
                const BidirectionalDijkstraResult result =
                    bidirectional_dijkstra(graph, source, target);
                EXPECT_EQ(result.distance, oracle.distance_to(target))
                    << "graph=" << graph_number << " source=" << source << " target=" << target;
                if (result.reachable()) {
                    ASSERT_FALSE(result.path.empty());
                    EXPECT_EQ(result.path.front(), source);
                    EXPECT_EQ(result.path.back(), target);
                    EXPECT_EQ(path_cost(graph, result.path), result.distance);
                } else {
                    EXPECT_TRUE(result.path.empty());
                }
            }
        }
    }
}

}  // namespace
}  // namespace addis_ch
