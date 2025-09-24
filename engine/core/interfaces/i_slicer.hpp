/**
 * @file i_slicer.hpp
 * @brief Interface for 3D mesh slicing functionality
 */

#pragma once

#include <vector>
#include <memory>
#include "i_mesh_loader.hpp"

namespace turbo_snail {

// Forward declarations
struct Mesh;
struct SlicingParameters;
struct Layer;
struct SlicingResult;

/**
 * @brief Interface for 3D mesh slicing functionality
 *
 * This interface defines the contract for converting 3D meshes into 2D layers
 * suitable for 3D printing.
 */
class ISlicer {
public:
    virtual ~ISlicer() = default;

    /**
     * @brief Slice a 3D mesh into 2D layers
     * @param mesh The 3D mesh to slice
     * @param params Slicing parameters and options
     * @return SlicingResult containing the sliced layers
     */
    virtual SlicingResult slice_mesh(const Mesh& mesh,
                                   const SlicingParameters& params) = 0;

    /**
     * @brief Calculate optimal layer heights based on model and parameters
     * @param mesh The 3D mesh
     * @param params Slicing parameters
     * @return Vector of layer heights (Z coordinates)
     */
    virtual std::vector<double> calculate_layer_heights(const Mesh& mesh,
                                                        const SlicingParameters& params) const = 0;

    /**
     * @brief Validate slicing parameters
     * @param params Parameters to validate
     * @return true if valid, false otherwise
     */
    virtual bool validate_parameters(const SlicingParameters& params) const = 0;

    /**
     * @brief Get estimated slicing time
     * @param mesh The 3D mesh
     * @param params Slicing parameters
     * @return Estimated time in seconds
     */
    virtual double estimate_slicing_time(const Mesh& mesh,
                                       const SlicingParameters& params) const = 0;
};

/**
 * @brief Interface for GPU-accelerated slicing
 */
class IGpuSlicer : public ISlicer {
public:
    ~IGpuSlicer() override = default;

    /**
     * @brief Check if GPU acceleration is available
     * @return true if GPU is available and initialized
     */
    virtual bool is_gpu_available() const = 0;

    /**
     * @brief Get GPU information
     * @return String describing GPU capabilities
     */
    virtual std::string get_gpu_info() const = 0;

    /**
     * @brief Initialize GPU resources
     * @return true if successful, false otherwise
     */
    virtual bool initialize_gpu() = 0;

    /**
     * @brief Release GPU resources
     */
    virtual void shutdown_gpu() = 0;

    /**
     * @brief Get GPU memory usage statistics
     * @return Memory usage info as string
     */
    virtual std::string get_gpu_memory_stats() const = 0;
};

/**
 * @brief Factory interface for creating slicers
 */
class ISlicerFactory {
public:
    virtual ~ISlicerFactory() = default;

    /**
     * @brief Create a CPU-based slicer
     * @return Unique pointer to CPU slicer
     */
    virtual std::unique_ptr<ISlicer> create_cpu_slicer() = 0;

    /**
     * @brief Create a GPU-accelerated slicer
     * @return Unique pointer to GPU slicer
     */
    virtual std::unique_ptr<IGpuSlicer> create_gpu_slicer() = 0;

    /**
     * @brief Create the best available slicer (GPU if available, otherwise CPU)
     * @return Unique pointer to the best available slicer
     */
    virtual std::unique_ptr<ISlicer> create_best_slicer() = 0;
};

} // namespace turbo_snail