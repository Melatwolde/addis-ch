#include <gtest/gtest.h>

#include <random>

#include "addis_ch/astar.hpp"
#include "addis_ch/dijkstra.hpp"

namespace addis_ch {
namespace {

TEST(AStarTest, FindsTheSameShortestDistanceAndPathCostAsDijkstra) {
    Graph graph(5);
    graph.latitude = {9.0000, 9.0000, 9.0000, 9.0000, 9.0000};
    graph.longitude = {38.0000, 38.0010, 38.0020, 38.0030, 38.0040};
    graph.add_edge(0, 1, 100);
    graph.add_edge(1, 4, 100);
    graph.add_edge(0, 2, 20);
    graph.add_edge(2, 3, 20);
    graph.add_edge(3, 4, 20);
    graph.finalize();

    const AStarResult result = astar(graph, 0, 4);
    EXPECT_EQ(result.distance, dijkstra_to_target(graph, 0, 4).distance);
    EXPECT_EQ(result.distance, 60U);
    EXPECT_EQ(result.path, (std::vector<NodeId>{0, 2, 3, 4}));
    EXPECT_GT(result.settled_nodes, 0U);
}

TEST(AStarTest, MatchesDijkstraOnRandomDirectedGeographicGraphs) {
    std::mt19937 random(0xA57A2U);
    std::bernoulli_distribution has_edge(0.30);
    std::uniform_int_distribution<Weight> edge_weight(1, 200);

    for (int graph_number = 0; graph_number < 20; ++graph_number) {
        constexpr NodeId node_count = 14;
        Graph graph(node_count);
        graph.latitude.resize(node_count);
        graph.longitude.resize(node_count);
        for (NodeId node = 0; node < node_count; ++node) {
            graph.latitude[node] = 8.9 + static_cast<double>(node / 4U) * 0.002;
            graph.longitude[node] = 38.7 + static_cast<double>(node % 4U) * 0.002;
        }
        for (NodeId from = 0; from < node_count; ++from) {
            for (NodeId to = 0; to < node_count; ++to) {
                if (from != to && has_edge(random)) {
                    graph.add_edge(from, to, edge_weight(random));
                }
            }
        }
        graph.finalize();

        for (NodeId source = 0; source < node_count; ++source) {
            for (NodeId target = 0; target < node_count; ++target) {
                const DijkstraQueryResult expected = dijkstra_to_target(graph, source, target);
                const AStarResult actual = astar(graph, source, target);
                EXPECT_EQ(actual.distance, expected.distance)
                    << "graph=" << graph_number << " source=" << source << " target=" << target;
                EXPECT_EQ(actual.reachable(), expected.reachable());
            }
        }
    }
}

}  // namespace
}  // namespace addis_ch
