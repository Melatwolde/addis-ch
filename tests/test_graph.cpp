#include <gtest/gtest.h>

#include <vector>

#include "addis_ch/graph.hpp"

namespace addis_ch {
namespace {

TEST(GraphTest, FinalizeProducesContiguousForwardAndReverseCsr) {
    Graph graph(4);  // Node 3 is deliberately isolated.
    graph.add_edge(0, 2, 7);
    graph.add_edge(0, 1, 5);
    graph.add_edge(2, 1, 3);
    graph.finalize();

    EXPECT_EQ(graph.node_count(), 4U);
    EXPECT_EQ(graph.edge_count(), 3U);
    EXPECT_EQ(graph.first_out, (std::vector<EdgeId>{0, 2, 2, 3, 3}));
    EXPECT_EQ(graph.head, (std::vector<NodeId>{2, 1, 1}));
    EXPECT_EQ(graph.weight, (std::vector<Weight>{7, 5, 3}));

    graph.build_reverse();

    // Incoming ranges: none for 0, (0->1, 2->1) for 1, (0->2) for 2,
    // and none for 3. Reverse weights stay paired with their source entries.
    EXPECT_EQ(graph.first_out_rev, (std::vector<EdgeId>{0, 0, 2, 3, 3}));
    EXPECT_EQ(graph.head_rev, (std::vector<NodeId>{0, 2, 0}));
    EXPECT_EQ(graph.weight_rev, (std::vector<Weight>{5, 3, 7}));
}

TEST(GraphTest, UndirectedConstructionStagesBothDirections) {
    Graph graph(2);
    graph.add_undirected_edge(0, 1, 11);
    graph.finalize();

    EXPECT_EQ(graph.first_out, (std::vector<EdgeId>{0, 1, 2}));
    EXPECT_EQ(graph.head, (std::vector<NodeId>{1, 0}));
    EXPECT_EQ(graph.weight, (std::vector<Weight>{11, 11}));
}

}  // namespace
}  // namespace addis_ch
