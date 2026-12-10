#include "addis_ch/osm_loader.hpp"

#include <cmath>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace addis_ch {

namespace {

struct TextEdge {
    NodeId from;
    NodeId to;
    Weight weight;
};

[[nodiscard]] bool is_blank(const std::string& line) {
    return line.find_first_not_of(" \t\r\n") == std::string::npos;
}

[[nodiscard]] NodeId parse_node_id(std::istringstream& fields, std::size_t line_number) {
    std::uint64_t value = 0;
    if (!(fields >> value) || value >= std::numeric_limits<NodeId>::max()) {
        throw std::runtime_error("invalid node id at line " + std::to_string(line_number));
    }
    return static_cast<NodeId>(value);
}

void require_end_of_record(std::istringstream& fields, std::size_t line_number) {
    std::string extra;
    if (fields >> extra) {
        throw std::runtime_error("too many fields at line " + std::to_string(line_number));
    }
}

}  // namespace

Graph OsmLoader::load_text(const std::filesystem::path& path, bool bidirectional) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("unable to open graph file: " + path.string());
    }

    std::vector<double> latitudes;
    std::vector<double> longitudes;
    std::vector<bool> node_seen;
    std::vector<TextEdge> edges;
    bool reading_edges = false;
    bool saw_node = false;
    std::string line;
    std::size_t line_number = 0;

    while (std::getline(input, line)) {
        ++line_number;
        if (is_blank(line)) {
            // A leading blank line is harmless. The first blank after a node
            // record is the intentionally unambiguous node/edge delimiter.
            if (saw_node) {
                reading_edges = true;
            }
            continue;
        }
        const std::size_t first_character = line.find_first_not_of(" \t\r\n");
        if (line[first_character] == '#') {
            continue;
        }

        std::istringstream fields(line);
        if (!reading_edges) {
            const NodeId id = parse_node_id(fields, line_number);
            double latitude = 0.0;
            double longitude = 0.0;
            if (!(fields >> latitude >> longitude) || !std::isfinite(latitude) ||
                !std::isfinite(longitude)) {
                throw std::runtime_error("invalid node coordinates at line " +
                                         std::to_string(line_number));
            }
            require_end_of_record(fields, line_number);
            const std::size_t index = id;
            if (index >= node_seen.size()) {
                node_seen.resize(index + 1U, false);
                latitudes.resize(index + 1U);
                longitudes.resize(index + 1U);
            }
            if (node_seen[index]) {
                throw std::runtime_error("duplicate node id at line " + std::to_string(line_number));
            }
            node_seen[index] = true;
            latitudes[index] = latitude;
            longitudes[index] = longitude;
            saw_node = true;
        } else {
            const NodeId from = parse_node_id(fields, line_number);
            const NodeId to = parse_node_id(fields, line_number);
            std::uint64_t parsed_weight = 0;
            if (!(fields >> parsed_weight) || parsed_weight > std::numeric_limits<Weight>::max()) {
                throw std::runtime_error("invalid edge weight at line " + std::to_string(line_number));
            }
            require_end_of_record(fields, line_number);
            edges.push_back({from, to, static_cast<Weight>(parsed_weight)});
        }
    }

    if (!saw_node) {
        throw std::runtime_error("graph file has no node section: " + path.string());
    }
    for (const bool seen : node_seen) {
        if (!seen) {
            throw std::runtime_error("node ids must be dense and zero-based");
        }
    }

    Graph graph(static_cast<NodeId>(node_seen.size()));
    graph.latitude = std::move(latitudes);
    graph.longitude = std::move(longitudes);
    for (const TextEdge& edge : edges) {
        if (edge.from >= graph.node_count() || edge.to >= graph.node_count()) {
            throw std::runtime_error("edge endpoint does not name a declared node");
        }
        if (bidirectional) {
            graph.add_undirected_edge(edge.from, edge.to, edge.weight);
        } else {
            graph.add_edge(edge.from, edge.to, edge.weight);
        }
    }
    graph.finalize();
    graph.build_reverse();
    return graph;
}

}  // namespace addis_ch
