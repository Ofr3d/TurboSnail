/**
 * @file mesh_loader.hpp
 * @brief Unified Mesh Loader
 *
 * Consolidates all input loading variants:
 * - multi_format_loader.hpp/cpp
 * - loader.hpp/cpp
 * - batch_loader.hpp/cpp
 * - STL, OBJ, 3MF, PLY, STEP parsers
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include "../engine/geometry/geometry_types.hpp"

namespace turbo_snail {
namespace io {

// Loading statistics
struct LoadStats {
    size_t triangles_loaded = 0;
    size_t vertices_loaded = 0;
    double file_size_mb = 0.0;
    double loading_time = 0.0;
    std::vector<std::string> errors;
    bool is_valid = false;
};

// Loading result
struct LoadResult {
    geometry::Mesh mesh;
    LoadStats stats;

    bool is_valid() const { return stats.is_valid; }
};

// Unified mesh loader for all formats
class MeshLoader {
public:
    MeshLoader();
    ~MeshLoader();

    // Main loading function - auto-detects format
    LoadResult load_model(const std::string& filename);

    // Format-specific loading functions
    LoadResult load_stl(const std::string& filename);
    LoadResult load_obj(const std::string& filename);
    LoadResult load_3mf(const std::string& filename);
    LoadResult load_ply(const std::string& filename);
    LoadResult load_step(const std::string& filename);

    // Utility functions
    static std::string get_file_extension(const std::string& filename);
    static bool is_supported_format(const std::string& extension);

private:
    // Internal parsers
    class StlParser;
    class ObjParser;
    class Mf3Parser;
    class PlyParser;
    class StepParser;

    std::unique_ptr<StlParser> m_stlParser;
    std::unique_ptr<ObjParser> m_objParser;
    std::unique_ptr<Mf3Parser> m_3mfParser;
    std::unique_ptr<PlyParser> m_plyParser;
    std::unique_ptr<StepParser> m_stepParser;

    // Error handling
    void add_error(LoadStats& stats, const std::string& error);
    void reset_stats(LoadStats& stats);
};

} // namespace io
} // namespace turbo_snail