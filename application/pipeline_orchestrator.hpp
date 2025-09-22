/**
 * @file pipeline_orchestrator.hpp
 * @brief Main pipeline orchestrator for TurboSnail
 */

#pragma once

#include "core/interfaces/i_mesh_loader.hpp"
#include "core/interfaces/i_slicer.hpp"
#include "core/interfaces/i_gcode_generator.hpp"
#include "config/gcode/print_config.hpp"
#include "config/presets/quality_preset.hpp"
#include "config/materials/material_profile.hpp"
#include "config/printers/printer_profile.hpp"

#include <memory>
#include <filesystem>
#include <chrono>

namespace turbo_snail {

/**
 * @brief Main pipeline orchestrator for the TurboSnail slicing engine
 *
 * This class orchestrates the entire slicing pipeline from model loading to G-code generation.
 * It uses dependency injection and interface-based programming to ensure modularity
 * and testability.
 */
class PipelineOrchestrator {
public:
    /**
     * @brief Constructor with dependency injection
     * @param mesh_loader_factory Factory for creating mesh loaders
     * @param slicer_factory Factory for creating slicers
     * @param gcode_generator_factory Factory for creating G-code generators
     */
    PipelineOrchestrator(
        std::unique_ptr<IMeshLoaderFactory> mesh_loader_factory,
        std::unique_ptr<ISlicerFactory> slicer_factory,
        std::unique_ptr<IGCodeGeneratorFactory> gcode_generator_factory);

    /**
     * @brief Execute the complete slicing pipeline
     * @param input_file Path to input 3D model file
     * @param output_file Path to output G-code file
     * @param settings Slicing settings and parameters
     * @return true if successful, false otherwise
     */
    bool execute_pipeline(
        const std::filesystem::path& input_file,
        const std::filesystem::path& output_file,
        const SlicerSettings& settings);

    /**
     * @brief Get pipeline execution statistics
     * @return Statistics about the last pipeline execution
     */
    struct PipelineStats {
        double total_time_seconds = 0.0;
        double loading_time_seconds = 0.0;
        double slicing_time_seconds = 0.0;
        double gcode_generation_time_seconds = 0.0;
        double file_write_time_seconds = 0.0;
        size_t triangles_processed = 0;
        size_t layers_generated = 0;
        size_t gcode_lines_generated = 0;
        double estimated_print_time_minutes = 0.0;
        double estimated_filament_usage_mm = 0.0;
    };

    PipelineStats get_last_pipeline_stats() const;

    /**
     * @brief Validate input file before processing
     * @param input_file Path to input file
     * @return true if valid, false otherwise
     */
    bool validate_input_file(const std::filesystem::path& input_file) const;

    /**
     * @brief Validate output directory
     * @param output_file Path to output file
     * @return true if valid, false otherwise
     */
    bool validate_output_directory(const std::filesystem::path& output_file) const;

    /**
     * @brief Cancel currently running pipeline
     */
    void cancel_pipeline();

    /**
     * @brief Check if pipeline is currently running
     * @return true if running, false otherwise
     */
    bool is_pipeline_running() const;

private:
    // Factory dependencies
    std::unique_ptr<IMeshLoaderFactory> mesh_loader_factory_;
    std::unique_ptr<ISlicerFactory> slicer_factory_;
    std::unique_ptr<IGCodeGeneratorFactory> gcode_generator_factory_;

    // Pipeline state
    bool pipeline_running_ = false;
    bool pipeline_cancelled_ = false;
    PipelineStats last_stats_;

    // Pipeline stages
    bool load_model_stage(
        const std::filesystem::path& input_file,
        const SlicerSettings& settings,
        std::unique_ptr<IMeshLoader>& loader,
        LoadingResult& loading_result);

    bool slice_model_stage(
        const LoadingResult& loading_result,
        const SlicerSettings& settings,
        std::unique_ptr<ISlicer>& slicer,
        SlicingResult& slicing_result);

    bool generate_gcode_stage(
        const SlicingResult& slicing_result,
        const SlicerSettings& settings,
        std::unique_ptr<IGCodeGenerator>& gcode_generator,
        GCodeGenerationResult& gcode_result);

    bool save_output_stage(
        const std::filesystem::path& output_file,
        const GCodeGenerationResult& gcode_result);

    // Helper methods
    ISlicer* create_best_slicer(const SlicerSettings& settings) const;
    IGCodeGenerator* create_best_gcode_generator(const SlicerSettings& settings) const;

    // Timing utilities
    class Timer {
    public:
        Timer() : start_time_(std::chrono::high_resolution_clock::now()) {}
        double elapsed_seconds() const {
            auto end_time = std::chrono::high_resolution_clock::now();
            return std::chrono::duration<double>(end_time - start_time_).count();
        }
    private:
        std::chrono::high_resolution_clock::time_point start_time_;
    };

    template<typename Func>
    auto measure_time(const std::string& stage_name, Func&& func) {
        Timer timer;
        auto result = func();
        auto elapsed = timer.elapsed_seconds();

        // Update appropriate timing in stats
        if (stage_name == "loading") {
            last_stats_.loading_time_seconds = elapsed;
        } else if (stage_name == "slicing") {
            last_stats_.slicing_time_seconds = elapsed;
        } else if (stage_name == "gcode_generation") {
            last_stats_.gcode_generation_time_seconds = elapsed;
        } else if (stage_name == "file_write") {
            last_stats_.file_write_time_seconds = elapsed;
        }

        return result;
    }
};

} // namespace turbo_snail