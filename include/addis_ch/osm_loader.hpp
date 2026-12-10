#pragma once

#include <filesystem>

#include "addis_ch/graph.hpp"

namespace addis_ch {

/**
 * Import entry points for OSM-derived graph data.
 *
 * PBF support deliberately has no dependency yet. `load_text` provides a
 * deterministic interchange format while the PBF importer is developed.
 */
class OsmLoader {
public:
    /**
     * Loads a two-section text graph and returns a finalized graph with reverse
     * CSR. Sections are node records then edge records, separated by a blank
     * line; see README.md for the exact format.
     */
    [[nodiscard]] static Graph load_text(const std::filesystem::path& path,
                                         bool bidirectional = true);
};

}  // namespace addis_ch
