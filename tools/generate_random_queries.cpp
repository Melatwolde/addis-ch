#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "addis_ch/astar.hpp"
#include "addis_ch/contraction_hierarchies.hpp"
#include "addis_ch/dijkstra.hpp"
#include "addis_ch/osm_loader.hpp"

namespace {

using addis_ch::NodeId;
using addis_ch::Weight;

struct Query {
    NodeId source;
    NodeId target;
};

struct Sample {
    std::uint64_t nanoseconds;
    std::size_t settled_nodes;
    Weight distance;
};

[[nodiscard]] std::uint64_t percentile(std::vector<std::uint64_t> values, double fraction) {
    std::sort(values.begin(), values.end());
    const std::size_t index = static_cast<std::size_t>(std::ceil(fraction * values.size())) - 1U;
    return values[index];
}

template <typename QueryFunction>
[[nodiscard]] std::vector<Sample> benchmark(const std::vector<Query>& queries, QueryFunction&& query) {
    std::vector<Sample> samples;
    samples.reserve(queries.size());
    for (const Query& item : queries) {
        const auto start = std::chrono::steady_clock::now();
        const auto result = query(item.source, item.target);
        const auto end = std::chrono::steady_clock::now();
        samples.push_back({static_cast<std::uint64_t>(
                               std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count()),
                           result.settled_nodes, result.distance});
    }
    return samples;
}

void print_row(std::string_view name, const std::vector<Sample>& samples) {
    std::vector<std::uint64_t> latency;
    latency.reserve(samples.size());
    std::uint64_t total_nanoseconds = 0;
    std::size_t total_settled = 0;
    for (const Sample& sample : samples) {
        latency.push_back(sample.nanoseconds);
        total_nanoseconds += sample.nanoseconds;
        total_settled += sample.settled_nodes;
    }
    const auto microseconds = [](std::uint64_t nanoseconds) { return static_cast<double>(nanoseconds) / 1'000.0; };
    std::cout << std::left << std::setw(14) << name << std::right << std::fixed << std::setprecision(2)
              << std::setw(12) << microseconds(total_nanoseconds) / 1'000.0
              << std::setw(12) << microseconds(percentile(latency, 0.50))
              << std::setw(12) << microseconds(percentile(latency, 0.90))
              << std::setw(12) << microseconds(percentile(latency, 0.99))
              << std::setw(12) << microseconds(percentile(latency, 0.999))
              << std::setw(16) << static_cast<double>(total_settled) / samples.size() << '\n';
}

[[nodiscard]] std::size_t parse_count(std::string_view text, const char* name) {
    try {
        const unsigned long long value = std::stoull(std::string(text));
        if (value == 0U) {
            throw std::invalid_argument("zero");
        }
        return static_cast<std::size_t>(value);
    } catch (const std::exception&) {
        throw std::invalid_argument(std::string("invalid ") + name);
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc < 2 || argc > 5) {
            std::cerr << "usage: addis_ch_benchmark <graph.txt> [query_count=1000] [seed=1] [--directed]\n";
            return EXIT_FAILURE;
        }
        const std::size_t requested_queries = argc >= 3 ? parse_count(argv[2], "query count") : 1000U;
        const std::uint64_t seed = argc >= 4 ? parse_count(argv[3], "seed") : 1U;
        const bool bidirectional_input = argc < 5 || std::string_view(argv[4]) != "--directed";
        if (argc == 5 && bidirectional_input) {
            throw std::invalid_argument("fourth argument must be --directed");
        }

        addis_ch::Graph graph = addis_ch::OsmLoader::load_text(argv[1], bidirectional_input);
        if (graph.node_count() < 2) {
            throw std::invalid_argument("benchmark graph needs at least two nodes");
        }
        std::mt19937_64 random(seed);
        std::uniform_int_distribution<NodeId> node(0, graph.node_count() - 1U);
        std::vector<Query> queries;
        queries.reserve(requested_queries);
        const std::size_t max_attempts = requested_queries * 1'000U;
        for (std::size_t attempts = 0; queries.size() < requested_queries && attempts < max_attempts; ++attempts) {
            const NodeId source = node(random);
            const NodeId target = node(random);
            if (source == target) {
                continue;
            }
            if (addis_ch::bidirectional_dijkstra(graph, source, target).reachable()) {
                queries.push_back({source, target});
            }
        }
        if (queries.size() != requested_queries) {
            throw std::runtime_error("could not generate enough connected query pairs");
        }
        const addis_ch::AStarContext astar_context(graph);
        // Preprocessing is intentionally outside the query benchmark. CH build
        // time and memory are separate deployment trade-offs from latency.
        const addis_ch::ContractionHierarchies hierarchy =
            addis_ch::ContractionHierarchies::build(graph);

        const std::vector<Sample> dijkstra_samples = benchmark(
            queries, [&graph](NodeId source, NodeId target) { return addis_ch::dijkstra_to_target(graph, source, target); });
        const std::vector<Sample> bidirectional_samples = benchmark(
            queries, [&graph](NodeId source, NodeId target) { return addis_ch::bidirectional_dijkstra(graph, source, target); });
        const std::vector<Sample> astar_samples = benchmark(
            queries, [&astar_context](NodeId source, NodeId target) {
                return addis_ch::astar(astar_context, source, target);
            });
        const std::vector<Sample> ch_samples = benchmark(
            queries, [&hierarchy](NodeId source, NodeId target) { return hierarchy.query(source, target); });
        for (std::size_t i = 0; i < queries.size(); ++i) {
            if (dijkstra_samples[i].distance != bidirectional_samples[i].distance ||
                dijkstra_samples[i].distance != astar_samples[i].distance) {
                throw std::logic_error("routing algorithms disagree on a generated query");
            }
        for (std::size_t i = 0; i < queries.size(); ++i) {
            if (dijkstra_samples[i].distance != ch_samples[i].distance) {
                throw std::logic_error("CH query disagrees with Dijkstra");
            }
        }
        }

        std::cout << "queries=" << queries.size() << " seed=" << seed << " nodes=" << graph.node_count()
                  << " edges=" << graph.edge_count() << "\n\n";
        std::cout << std::left << std::setw(14) << "algorithm" << std::right << std::setw(12) << "total ms"
                  << std::setw(12) << "p50 us" << std::setw(12) << "p90 us" << std::setw(12) << "p99 us"
                  << std::setw(12) << "p99.9 us" << std::setw(16) << "avg settled" << '\n';
        print_row("Dijkstra", dijkstra_samples);
        print_row("BiDijkstra", bidirectional_samples);
        print_row("A*", astar_samples);
        print_row("CH", ch_samples);
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "benchmark error: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
