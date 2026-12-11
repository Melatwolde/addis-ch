#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "addis_ch/contraction_hierarchies.hpp"
#include "addis_ch/query_server.hpp"

namespace addis_ch {
namespace {

TEST(QueryServerTest, ConcurrentRequestsMatchExpectedRoutes) {
    Graph graph(5);
    graph.add_undirected_edge(0, 1, 2);
    graph.add_undirected_edge(1, 2, 3);
    graph.add_undirected_edge(2, 3, 4);
    graph.add_undirected_edge(3, 4, 5);
    graph.add_undirected_edge(0, 4, 30);
    graph.finalize();

    const auto hierarchy = std::make_shared<const ContractionHierarchies>(
        ContractionHierarchies::build(graph));
    QueryServer server(hierarchy, 3);
    EXPECT_EQ(server.worker_count(), 3U);

    std::vector<std::future<ContractionHierarchyResult>> responses;
    for (int request = 0; request < 128; ++request) {
        responses.push_back(server.submit({0, 4}));
    }
    for (auto& response : responses) {
        EXPECT_EQ(response.get().distance, 14U);
    }
}

}  // namespace
}  // namespace addis_ch
