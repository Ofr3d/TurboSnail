/**
 * @file i_mesh_loader.hpp
 * @brief Interface for 3D mesh loaders
 */

#pragma once

#include <string>
#include <memory>
#include <filesystem>

namespace turbo_snail {

// Forward declarations
struct Mesh;
struct LoadingParameters;
struct LoadingResult;

/**
 * @brief Interface for 3D mesh loading functionality
 *
 * This interface defines the contract for loading 3D models from various file formats.
 * Implementations should support STL, OBJ, 3MF, PLY, and STEP formats.
 */
class IMeshLoader {
public:
    virtual ~IMeshLoader() = default;

    /**
     * @brief Load a 3D model from file
     * @param filepath Path to the model file
     * @param params Loading parameters and options
     * @return LoadingResult containing the loaded mesh and statistics
     */
    virtual LoadingResult load_model(const std::filesystem::path& filepath,
                                   const LoadingParameters& params) = 0;

    /**
     * @brief Check if a file format is supported
     * @param extension File extension (e.g., ".stl", ".obj")
     * @return true if supported, false otherwise
     */
    virtual bool is_format_supported(const std::string& extension) const = 0;

    /**
     * @brief Get list of supported file extensions
     * @return Vector of supported file extensions
     */
    virtual std::vector<std::string> get_supported_extensions() const = 0;

    /**
     * @brief Validate mesh integrity after loading
     * @param mesh The mesh to validate
     * @return true if valid, false otherwise
     */
    virtual bool validate_mesh(const Mesh& mesh) const = 0;
};

/**
 * @brief Factory interface for creating mesh loaders
 */
class IMeshLoaderFactory {
public:
    virtual ~IMeshLoaderFactory() = default;

    /**
     * @brief Create a mesh loader for the specified file format
     * @param filepath Path to the file
     * @return Unique pointer to the appropriate loader
     */
    virtual std::unique_ptr<IMeshLoader> create_loader(const std::filesystem::path& filepath) = 0;

    /**
     * @brief Create a multi-format loader that handles all supported formats
     * @return Unique pointer to a multi-format loader
     */
    virtual std::unique_ptr<IMeshLoader> create_multi_format_loader() = 0;
};

} // namespace turbo_snail