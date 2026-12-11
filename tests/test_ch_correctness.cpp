#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <vector>

#include "addis_ch/contraction_hierarchies.hpp"
#include "addis_ch/dijkstra.hpp"

namespace addis_ch {
namespace {

struct AuditQuery {
    NodeId source;
    NodeId target;
};

struct AuditMismatch {
    AuditQuery pair;
    Weight dijkstra;
    Weight ch;
};

[[nodiscard]] std::uint64_t percentile(std::vector<std::uint64_t> values, double fraction) {
    std::sort(values.begin(), values.end());
    if (values.empty()) {
        return 0;
    }
    const std::size_t index =
        std::min(values.size() - 1U,
                 static_cast<std::size_t>(std::ceil(fraction * values.size())) - 1U);
    return values[index];
}

[[nodiscard]] std::size_t configured_query_count() {
    if (const char* text = std::getenv("CH_STRESS_QUERIES")) {
        const unsigned long long parsed = std::stoull(text);
        return parsed == 0 ? 2'000U : static_cast<std::size_t>(parsed);
    }
    if (const char* text = std::getenv("CH_STRESS_MODE")) {
        if (std::string(text) == "1" || std::string(text) == "true") {
            return 10'000U;
        }
    }
    return 2'000U;
}

[[nodiscard]] Weight absolute_difference(Weight lhs, Weight rhs) {
    if (lhs == INF || rhs == INF) {
        return lhs == rhs ? 0U : INF;
    }
    return lhs >= rhs ? lhs - rhs : rhs - lhs;
}

void print_query_case(const char* label, const ContractionHierarchies& hierarchy,
                      const Graph& graph, NodeId source, NodeId target) {
    const Weight dijkstra_distance = dijkstra_to_target(graph, source, target).distance;
    const Weight ch_distance = hierarchy.query(source, target).distance;
    EXPECT_EQ(ch_distance, dijkstra_distance)
        << label << " source=" << source << " target=" << target;
}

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

TEST(ContractionHierarchiesTest, HandlesDirectedPathologicalCases) {
    Graph graph(12);
    graph.add_edge(0, 1, 1);
    graph.add_edge(1, 2, 1);
    graph.add_edge(0, 3, 1);
    graph.add_edge(3, 2, 1);
    graph.add_edge(2, 4, 0);
    graph.add_edge(4, 5, 5);
    graph.add_edge(0, 5, 100);
    graph.add_edge(6, 7, 2);
    graph.add_edge(7, 8, 3);
    graph.add_edge(8, 6, 4);
    graph.add_edge(9, 10, 20);
    graph.add_edge(10, 11, 30);
    graph.finalize();

    const ContractionHierarchies hierarchy = ContractionHierarchies::build(graph);
    print_query_case("zero-weight diamond", hierarchy, graph, 0, 5);
    print_query_case("directed cycle", hierarchy, graph, 6, 8);
    print_query_case("isolated component", hierarchy, graph, 9, 0);
    print_query_case("reverse unreachable", hierarchy, graph, 5, 0);
    print_query_case("isolated node", hierarchy, graph, 11, 11);
}

TEST(ContractionHierarchiesTest, BrutalRandomAllPairsMatchDijkstraExactly) {
    std::mt19937 random(0xC0A7AC7U);
    std::bernoulli_distribution has_edge(0.30);
    std::uniform_int_distribution<Weight> edge_weight(1, 100);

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

TEST(ContractionHierarchiesTest, RoadNetworkAudit) {
    constexpr NodeId rows = 40;
    constexpr NodeId columns = 75;
    constexpr NodeId node_count = rows * columns;

    std::mt19937 random(0xA17A6C3U);
    std::uniform_int_distribution<Weight> edge_weight(1, 200);
    std::uniform_int_distribution<NodeId> node(0, node_count - 1U);

    Graph graph(node_count);
    for (NodeId row = 0; row < rows; ++row) {
        for (NodeId column = 0; column < columns; ++column) {
            const NodeId from = row * columns + column;
            if (column + 1U < columns) {
                const NodeId to = from + 1U;
                const Weight cost = edge_weight(random);
                graph.add_undirected_edge(from, to, cost);
            }
            if (row + 1U < rows) {
                const NodeId to = from + columns;
                const Weight cost = edge_weight(random);
                graph.add_undirected_edge(from, to, cost);
            }
        }
    }
    graph.finalize();

    const ContractionHierarchies hierarchy = ContractionHierarchies::build(graph);
    const std::size_t requested = configured_query_count();
    std::vector<AuditQuery> queries;
    queries.reserve(requested);
    std::vector<std::uint64_t> dijkstra_times;
    std::vector<std::uint64_t> ch_times;
    dijkstra_times.reserve(requested + 10U);
    ch_times.reserve(requested + 10U);

    for (std::size_t attempts = 0;
         queries.size() < requested && attempts < requested * 1'000U;
         ++attempts) {
        const NodeId source = node(random);
        const NodeId target = node(random);
        if (source == target) {
            continue;
        }
        queries.push_back({source, target});
    }
    ASSERT_EQ(queries.size(), requested);

    std::size_t mismatch_count = 0;
    Weight maximum_difference = 0;
    AuditMismatch smallest_mismatch{};
    std::size_t queries_tested = 0;

    const auto record = [&](const AuditQuery& pair, Weight dijkstra_distance,
                            Weight ch_distance) {
        const Weight difference = absolute_difference(dijkstra_distance, ch_distance);
        if (difference != 0) {
            if (mismatch_count == 0 ||
                pair.source + pair.target < smallest_mismatch.pair.source + smallest_mismatch.pair.target ||
                (pair.source + pair.target == smallest_mismatch.pair.source + smallest_mismatch.pair.target &&
                 pair.source < smallest_mismatch.pair.source)) {
                smallest_mismatch = {pair, dijkstra_distance, ch_distance};
            }
            ++mismatch_count;
            maximum_difference = std::max(maximum_difference, difference);
        }
    };

    for (NodeId value = 0; value < 20U; ++value) {
        const NodeId sample = (value * 251U) % node_count;
        const auto dijkstra_start = std::chrono::steady_clock::now();
        const Weight dijkstra_distance = dijkstra_to_target(graph, sample, sample).distance;
        dijkstra_times.push_back(static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now() - dijkstra_start).count()));
        const auto ch_start = std::chrono::steady_clock::now();
        const Weight ch_distance = hierarchy.query(sample, sample).distance;
        ch_times.push_back(static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now() - ch_start).count()));
        record({sample, sample}, dijkstra_distance, ch_distance);
        ++queries_tested;
    }

    for (const AuditQuery& pair : queries) {
        const auto dijkstra_start = std::chrono::steady_clock::now();
        const Weight dijkstra_distance = dijkstra_to_target(graph, pair.source, pair.target).distance;
        dijkstra_times.push_back(static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now() - dijkstra_start).count()));

        const auto ch_start = std::chrono::steady_clock::now();
        const Weight ch_distance = hierarchy.query(pair.source, pair.target).distance;
        ch_times.push_back(static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now() - ch_start).count()));

        record(pair, dijkstra_distance, ch_distance);
        ++queries_tested;
    }

    Graph unreachable(6);
    unreachable.add_edge(0, 1, 7);
    unreachable.add_edge(1, 2, 9);
    unreachable.add_edge(3, 4, 11);
    unreachable.finalize();
    const ContractionHierarchies unreachable_hierarchy =
        ContractionHierarchies::build(unreachable);
    for (NodeId source = 0; source < unreachable.node_count(); ++source) {
        for (NodeId target = 0; target < unreachable.node_count(); ++target) {
            const AuditQuery pair{source, target};
            const Weight dijkstra_distance =
                dijkstra_to_target(unreachable, source, target).distance;
            const Weight ch_distance = unreachable_hierarchy.query(source, target).distance;
            if (dijkstra_distance == INF || ch_distance == INF) {
                record(pair, dijkstra_distance, ch_distance);
            } else {
                record(pair, dijkstra_distance, ch_distance);
            }
            ++queries_tested;
        }
    }

    const std::uint64_t dijkstra_p50 = percentile(dijkstra_times, 0.50);
    const std::uint64_t dijkstra_p99 = percentile(dijkstra_times, 0.99);
    const std::uint64_t ch_p50 = percentile(ch_times, 0.50);
    const std::uint64_t ch_p99 = percentile(ch_times, 0.99);

    const std::size_t total_queries = queries_tested;
    std::cout << "\nCH CORRECTNESS SUMMARY\n"
              << "Nodes: " << graph.node_count() << " Edges: " << graph.edge_count() << "\n"
              << "Queries tested: " << total_queries << "\n"
              << "Mismatches: " << mismatch_count << "\n"
              << "Maximum absolute difference: " << maximum_difference << "\n"
              << "Dijkstra p50/p99: " << dijkstra_p50 / 1'000.0 << "/"
              << dijkstra_p99 / 1'000.0 << " us\n"
              << "CH p50/p99: " << ch_p50 / 1'000.0 << "/"
              << ch_p99 / 1'000.0 << " us\n";

    if (mismatch_count != 0) {
        const AuditMismatch& mismatch = smallest_mismatch;
        std::cerr << "\nSMALLEST FAILING PAIR\n"
                  << "source=" << mismatch.pair.source
                  << " target=" << mismatch.pair.target << "\n"
                  << "Dijkstra path cost=" << mismatch.dijkstra
                  << " CH path cost=" << mismatch.ch << "\n";
        if (mismatch.pair.source < hierarchy.rank().size() &&
            mismatch.pair.target < hierarchy.rank().size()) {
            std::cerr << "node ranks: source_rank=" << hierarchy.rank()[mismatch.pair.source]
                      << " target_rank=" << hierarchy.rank()[mismatch.pair.target] << "\n";
        }
        std::cerr << "Likely cause: missing/incorrect shortcut, incomplete witness search, "
                     "or rank/upward-CSR construction bug. Compare contracting endpoints and "
                     "verify the witness-independent path from source to target.\n";
        std::cerr << "CH CORRECTNESS SUMMARY: FAIL\n";
        EXPECT_EQ(mismatch_count, 0U) << "CH distance disagrees with Dijkstra";
    } else {
        std::cout << "ALL QUERIES PASSED\n";
    }
}

}  // namespace
}  // namespace addis_ch
