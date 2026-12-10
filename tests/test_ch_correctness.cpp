#include <gtest/gtest.h>

#include <algorithm>
#include <numeric>
#include <random>
#include <vector>

#include "addis_ch/contraction_hierarchies.hpp"
#include "addis_ch/dijkstra.hpp"

namespace addis_ch {
namespace {

TEST(ContractionHierarchiesTest, MatchesDijkstraOnKnownDirectedGraph) {
    Graph graph(7);
    graph.add_edge(0, 1, 3);
    graph.add_edge(0, 2, 10);
    graph.add_edge(1, 2, 2);
    graph.add_edge(1, 3, 7);
    graph.add_edge(2, 3, 1);
    graph.add_edge(3, 4, 4);
    graph.add_edge(4, 5, 5);
    graph.add_edge(0, 5, 40);
    graph.finalize();

    const ContractionHierarchies hierarchy = ContractionHierarchies::build(graph);
    EXPECT_EQ(hierarchy.query(0, 5).distance, 15U);
    EXPECT_EQ(hierarchy.query(5, 0).distance, INF);
    EXPECT_EQ(hierarchy.query(3, 3).distance, 0U);
    EXPECT_EQ(hierarchy.rank().size(), graph.node_count());
}

TEST(ContractionHierarchiesTest, HonorsAnExplicitContractionOrder) {
    Graph graph(4);
    graph.add_edge(0, 1, 2);
    graph.add_edge(1, 2, 3);
    graph.add_edge(2, 3, 4);
    graph.add_edge(0, 3, 20);
    graph.finalize();

    ContractionHierarchyOptions options;
    options.order = {1, 2, 0, 3};
    const ContractionHierarchies hierarchy = ContractionHierarchies::build(graph, options);
    EXPECT_EQ(hierarchy.rank(), (std::vector<NodeId>{2, 0, 1, 3}));
    EXPECT_EQ(hierarchy.query(0, 3).distance, dijkstra_to_target(graph, 0, 3).distance);
}

TEST(ContractionHierarchiesTest, BrutalRandomAllPairsMatchDijkstraExactly) {
    std::mt19937 random(0xC0A7AC7U);
    std::bernoulli_distribution has_edge(0.30);
    std::uniform_int_distribution<Weight> edge_weight(1, 100);

    // The combination of sparse and dense random directed graphs exercises
    // disconnected components, asymmetric shortcuts, and many witness ties.
    for (int graph_number = 0; graph_number < 50; ++graph_number) {
        constexpr NodeId node_count = 11;
        Graph graph(node_count);
        for (NodeId from = 0; from < node_count; ++from) {
            for (NodeId to = 0; to < node_count; ++to) {
                if (from != to && has_edge(random)) {
                    graph.add_edge(from, to, edge_weight(random));
                }
            }
        }
        graph.finalize();
        const ContractionHierarchies hierarchy = ContractionHierarchies::build(graph);

        for (NodeId source = 0; source < node_count; ++source) {
            for (NodeId target = 0; target < node_count; ++target) {
                const Weight expected = dijkstra_to_target(graph, source, target).distance;
                const ContractionHierarchyResult actual = hierarchy.query(source, target);
                EXPECT_EQ(actual.distance, expected)
                    << "graph=" << graph_number << " source=" << source << " target=" << target;
            }
        }
    }
}

}  // namespace
}  // namespace addis_ch
