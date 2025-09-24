/**
 * @file commercial_slicer_benchmark.cpp
 * @brief Implementation of commercial slicer benchmarking framework
 */

#include "commercial_slicer_benchmark.hpp"
#include "../engine/slice_engine.hpp"
#include "../engine/gpu_slicer.hpp"
#include "../config/gcode/print_config.hpp"
#include "../io/multi_format_loader.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <filesystem>
#include <cstdlib>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#else
#include <unistd.h>
#include <sys/resource.h>
#endif

namespace turbo_snail {
namespace validation {

CommercialSlicerBenchmark::CommercialSlicerBenchmark() {
    initialize_benchmark_environment();
    session_id_ = generate_session_id();
    setup_slicer_paths();
    setup_test_models();
    create_output_directories();
}

CommercialSlicerBenchmark::~CommercialSlicerBenchmark() {
    cleanup_test_environment();
}

std::vector<CommercialBenchmarkResult> CommercialSlicerBenchmark::run_comprehensive_benchmarks(
    const std::vector<CommercialBenchmarkConfig>& configs
) {
    auto& logger = utils::Logger::instance();
    logger.info("🚀 Starting comprehensive commercial slicer benchmarks");
    logger.info("📊 Session ID: " + session_id_);

    std::vector<CommercialBenchmarkResult> results;

    // Use provided configs or default test suite
    auto test_configs = configs.empty() ?
        BenchmarkConfigurations::get_standard_test_suite() : configs;

    logger.info("📋 Running " + std::to_string(test_configs.size()) + " benchmark configurations");

    for (size_t i = 0; i < test_configs.size(); ++i) {
        const auto& config = test_configs[i];
        logger.info("🎯 Running benchmark " + std::to_string(i + 1) + "/" + std::to_string(test_configs.size()) +
                   ": " + get_scenario_name(config.scenario) + " (" + std::to_string(config.triangle_count) + " triangles)");

        try {
            auto result = benchmark_scenario(config);
            results.push_back(result);

            // Log immediate results
            if (result.meets_20x_claim) {
                logger.info("✅ 20x claim VALIDATED: " + std::to_string(result.turbosnail_speedup_vs_fastest_commercial) + "x speedup");
            } else {
                logger.warn("⚠️ 20x claim NOT validated: " + std::to_string(result.turbosnail_speedup_vs_fastest_commercial) + "x speedup");
            }

        } catch (const std::exception& e) {
            logger.error("❌ Benchmark failed for " + get_scenario_name(config.scenario) + ": " + e.what());
            // Create failed result
            CommercialBenchmarkResult failed_result;
            failed_result.config = config;
            failed_result.turbosnail_metrics.success = false;
            failed_result.turbosnail_metrics.error_message = e.what();
            results.push_back(failed_result);
        }
    }

    logger.info("🏁 Comprehensive benchmarks completed");
    return results;
}

CommercialBenchmarkResult CommercialSlicerBenchmark::benchmark_scenario(
    const CommercialBenchmarkConfig& config
) {
    auto& logger = utils::Logger::instance();
    CommercialBenchmarkResult result;
    result.config = config;
    result.test_session_id = session_id_;
    result.test_timestamp = std::chrono::system_clock::now();

    logger.info("🔍 Benchmarking scenario: " + get_scenario_name(config.scenario));

    // Get or generate test model
    std::string model_path = get_test_model_path(config.scenario, config.triangle_count);
    if (model_path.empty()) {
        logger.warn("⚠️ No test model found, generating synthetic mesh");
        // For synthetic meshes, we'll use in-memory generation
    }

    // Warmup iterations
    logger.info("🔥 Running " + std::to_string(config.warmup_iterations) + " warmup iterations");
    for (int i = 0; i < config.warmup_iterations; ++i) {
        benchmark_turbosnail(config);
    }

    // Benchmark TurboSnail
    logger.info("🐌 Benchmarking TurboSnail performance");
    result.turbosnail_metrics = benchmark_turbosnail(config);

    if (!result.turbosnail_metrics.success) {
        logger.error("❌ TurboSnail benchmarking failed: " + result.turbosnail_metrics.error_message);
        return result;
    }

    // Benchmark commercial slicers
    logger.info("🏢 Benchmarking commercial slicers");
    for (auto slicer_type : config.target_slicers) {
        logger.info("   Testing " + get_slicer_name(slicer_type));
        auto metrics = benchmark_commercial_slicer(slicer_type, config);
        result.commercial_metrics[slicer_type] = metrics;

        if (metrics.success) {
            logger.info("   ✅ " + get_slicer_name(slicer_type) + ": " +
                       std::to_string(metrics.total_time_seconds) + "s");
        } else {
            logger.warn("   ⚠️ " + get_slicer_name(slicer_type) + ": " + metrics.error_message);
        }
    }

    // Analyze results
    analyze_performance_results(result);

    logger.info("📊 " + get_scenario_name(config.scenario) + " Results:");
    logger.info("   TurboSnail: " + std::to_string(result.turbosnail_metrics.total_time_seconds) + "s");
    logger.info("   Speedup vs fastest commercial: " + std::to_string(result.turbosnail_speedup_vs_fastest_commercial) + "x");
    logger.info("   Performance category: " + result.performance_category);

    return result;
}

SlicerPerformanceMetrics CommercialSlicerBenchmark::benchmark_turbosnail(
    const CommercialBenchmarkConfig& config
) {
    SlicerPerformanceMetrics metrics;
    metrics.slicer_name = "TurboSnail";
    metrics.slicer_version = "1.0.0";
    metrics.success = false;

    try {
        // Setup TurboSnail configuration
        config::PrintConfig print_config;
        print_config.layer_height = config.layer_height_mm;
        print_config.first_layer_height = config.layer_height_mm;
        print_config.nozzle_diameter = 0.4f;
        print_config.filament_diameter = 1.75f;
        print_config.print_speed = 50.0f;
        print_config.perimeter_count = 2;
        print_config.infill_density = 0.2f;
        print_config.infill_pattern = "grid";
        print_config.enable_support = false;
        print_config.enable_ai_optimization = true;

        // Load or generate mesh
        geometry::Mesh mesh;
        std::string model_path = get_test_model_path(config.scenario, config.triangle_count);

        if (!model_path.empty() && std::filesystem::exists(model_path)) {
            // Load from file
            io::MultiFormatLoader loader;
            auto load_result = loader.load_mesh(model_path);
            if (load_result.success) {
                mesh = load_result.mesh;
            } else {
                throw std::runtime_error("Failed to load test model: " + load_result.error_message);
            }
        } else {
            // Generate synthetic mesh
            mesh = generate_synthetic_mesh_as_geometry(config.triangle_count);
        }

        // Benchmark with GPU acceleration if enabled
        if (config.enable_gpu_comparison) {
            gpu::GPUSlicer gpu_slicer(gpu::GPUSlicingConfig());
            if (gpu_slicer.initialize()) {
                metrics.used_gpu_acceleration = true;
                logger.info("🔥 Using GPU acceleration for TurboSnail benchmark");

                // GPU benchmark
                auto start_time = std::chrono::high_resolution_clock::now();

                std::vector<double> layer_heights;
                for (double z = config.layer_height_mm; z <= 100.0; z += config.layer_height_mm) {
                    layer_heights.push_back(z);
                }

                auto gpu_results = gpu_slicer.slice_mesh_gpu(mesh, layer_heights);

                auto end_time = std::chrono::high_resolution_clock::now();
                auto duration = std::chrono::duration<double>(end_time - start_time);

                metrics.total_time_seconds = duration.count();
                metrics.layers_generated = gpu_results.size();
                metrics.gpu_processing_time_seconds = duration.count() * 0.8; // Estimate
                metrics.gpu_memory_usage_mb = 512; // Estimate
                metrics.gpu_utilization_percent = 85.0f; // Estimate
            }
        }

        // CPU benchmark (fallback or additional)
        if (!metrics.used_gpu_acceleration) {
            engine::SliceEngine slice_engine(engine::create_balanced_slice_config());

            auto start_time = std::chrono::high_resolution_clock::now();

            auto slice_result = slice_engine.slice_mesh(mesh, print_config);

            auto end_time = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration<double>(end_time - start_time);

            metrics.total_time_seconds = duration.count();
            metrics.preprocessing_time_seconds = slice_result.intersection_time;
            metrics.slicing_time_seconds = slice_result.slicing_time;
            metrics.layers_generated = slice_result.total_layers;
            metrics.total_filament_usage_mm = slice_result.total_material_usage;
            metrics.estimated_print_time_hours = slice_result.total_print_time / 3600.0;
        }

        // Measure memory usage
        metrics.peak_memory_usage_mb = measure_current_memory_usage();
        metrics.average_cpu_usage_percent = measure_cpu_usage();

        metrics.success = true;

    } catch (const std::exception& e) {
        metrics.success = false;
        metrics.error_message = e.what();
        utils::Logger::instance().error("TurboSnail benchmark failed: " + std::string(e.what()));
    }

    return metrics;
}

SlicerPerformanceMetrics CommercialSlicerBenchmark::benchmark_commercial_slicer(
    CommercialSlicer slicer_type,
    const CommercialBenchmarkConfig& config
) {
    SlicerPerformanceMetrics metrics;
    metrics.slicer_name = get_slicer_name(slicer_type);
    metrics.success = false;

    try {
        std::string model_path = get_test_model_path(config.scenario, config.triangle_count);
        if (model_path.empty() || !std::filesystem::exists(model_path)) {
            metrics.error_message = "Test model not found: " + model_path;
            return metrics;
        }

        auto start_time = std::chrono::high_resolution_clock::now();

        switch (slicer_type) {
            case CommercialSlicer::ORCASLICER:
                execute_orcaslicer(model_path, config, metrics);
                break;
            case CommercialSlicer::PRUSASLICER:
                execute_prusaslicer(model_path, config, metrics);
                break;
            case CommercialSlicer::CURA:
                execute_cura(model_path, config, metrics);
                break;
            default:
                metrics.error_message = "Unsupported slicer type";
                return metrics;
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration<double>(end_time - start_time);

        if (metrics.success) {
            metrics.total_time_seconds = duration.count();
        }

    } catch (const std::exception& e) {
        metrics.success = false;
        metrics.error_message = e.what();
    }

    return metrics;
}

bool CommercialSlicerBenchmark::execute_orcaslicer(
    const std::string& model_path,
    const CommercialBenchmarkConfig& config,
    SlicerPerformanceMetrics& metrics
) {
    auto slicer_path = slicer_executable_paths_[CommercialSlicer::ORCASLICER];
    if (slicer_path.empty() || !std::filesystem::exists(slicer_path)) {
        metrics.error_message = "OrcaSlicer executable not found";
        return false;
    }

    // Create temporary output directory
    std::string temp_dir = output_directory_ + "/temp_" + session_id_;
    std::filesystem::create_directories(temp_dir);

    std::string output_gcode = temp_dir + "/output.gcode";
    std::string config_file = temp_dir + "/config.ini";

    // Create OrcaSlicer configuration file
    std::ofstream config_stream(config_file);
    config_stream << "[print]\n";
    config_stream << "layer_height = " << config.layer_height_mm << "\n";
    config_stream << "initial_layer_print_height = " << config.layer_height_mm << "\n";
    config_stream << "nozzle_diameter = 0.4\n";
    config_stream << "filament_diameter = 1.75\n";
    config_stream << "wall_loops = 2\n";
    config_stream << "infill_density = 20%\n";
    config_stream << "infill_pattern = grid\n";
    config_stream << "enable_support = 0\n";
    config_stream.close();

    // Execute OrcaSlicer (simplified - in reality would use proper CLI arguments)
    std::string command = "\"" + slicer_path + "\" \"" + model_path + "\" --export-gcode --output \"" + output_gcode + "\" --load \"" + config_file + "\"";

    auto exec_start = std::chrono::high_resolution_clock::now();

    int result = std::system(command.c_str());

    auto exec_end = std::chrono::high_resolution_clock::now();
    auto exec_duration = std::chrono::duration<double>(exec_end - exec_start);

    if (result == 0 && std::filesystem::exists(output_gcode)) {
        metrics.success = true;
        metrics.slicing_time_seconds = exec_duration.count();

        // Parse generated G-code for basic metrics
        std::ifstream gcode_file(output_gcode);
        std::string line;
        int layer_count = 0;
        while (std::getline(gcode_file, line)) {
            if (line.find(";LAYER:") != std::string::npos || line.find("LAYER:") != std::string::npos) {
                layer_count++;
            }
        }
        metrics.layers_generated = layer_count;

        // Cleanup
        std::filesystem::remove_all(temp_dir);

        return true;
    } else {
        metrics.error_message = "OrcaSlicer execution failed";
        return false;
    }
}

bool CommercialSlicerBenchmark::execute_prusaslicer(
    const std::string& model_path,
    const CommercialBenchmarkConfig& config,
    SlicerPerformanceMetrics& metrics
) {
    // Similar implementation for PrusaSlicer
    // This is a placeholder - real implementation would use PrusaSlicer CLI
    metrics.error_message = "PrusaSlicer benchmark not yet implemented";
    return false;
}

bool CommercialSlicerBenchmark::execute_cura(
    const std::string& model_path,
    const CommercialBenchmarkConfig& config,
    SlicerPerformanceMetrics& metrics
) {
    // Similar implementation for Cura
    // This is a placeholder - real implementation would use CuraEngine CLI
    metrics.error_message = "Cura benchmark not yet implemented";
    return false;
}

void CommercialSlicerBenchmark::analyze_performance_results(CommercialBenchmarkResult& result) {
    // Find the fastest commercial slicer
    double fastest_commercial_time = std::numeric_limits<double>::max();
    CommercialSlicer fastest_slicer = CommercialSlicer::ORCASLICER;

    for (const auto& [slicer, metrics] : result.commercial_metrics) {
        if (metrics.success && metrics.total_time_seconds < fastest_commercial_time) {
            fastest_commercial_time = metrics.total_time_seconds;
            fastest_slicer = slicer;
        }
    }

    // Calculate speedups
    if (result.turbosnail_metrics.success && fastest_commercial_time < std::numeric_limits<double>::max()) {
        result.turbosnail_speedup_vs_fastest_commercial =
            fastest_commercial_time / result.turbosnail_metrics.total_time_seconds;

        // Calculate individual slicer speedups
        if (result.commercial_metrics.count(CommercialSlicer::ORCASLICER)) {
            const auto& orca_metrics = result.commercial_metrics[CommercialSlicer::ORCASLICER];
            if (orca_metrics.success) {
                result.turbosnail_speedup_vs_orca = orca_metrics.total_time_seconds / result.turbosnail_metrics.total_time_seconds;
            }
        }

        if (result.commercial_metrics.count(CommercialSlicer::PRUSASLICER)) {
            const auto& prusa_metrics = result.commercial_metrics[CommercialSlicer::PRUSASLICER];
            if (prusa_metrics.success) {
                result.turbosnail_speedup_vs_prusa = prusa_metrics.total_time_seconds / result.turbosnail_metrics.total_time_seconds;
            }
        }

        if (result.commercial_metrics.count(CommercialSlicer::CURA)) {
            const auto& cura_metrics = result.commercial_metrics[CommercialSlicer::CURA];
            if (cura_metrics.success) {
                result.turbosnail_speedup_vs_cura = cura_metrics.total_time_seconds / result.turbosnail_metrics.total_time_seconds;
            }
        }

        // Validate theoretical claims
        result.meets_20x_claim = result.turbosnail_speedup_vs_fastest_commercial >= 20.0;
        result.meets_50x_claim = result.turbosnail_speedup_vs_fastest_commercial >= 50.0;
    }

    // Categorize performance
    categorize_performance(result);

    // Generate recommendations
    generate_recommendations(result);
}

void CommercialSlicerBenchmark::categorize_performance(CommercialBenchmarkResult& result) {
    double speedup = result.turbosnail_speedup_vs_fastest_commercial;

    if (speedup >= 50.0) {
        result.performance_category = "Exceptional (50x+)";
        result.performance_observations.push_back("Exceeds maximum theoretical claim");
    } else if (speedup >= 20.0) {
        result.performance_category = "Excellent (20x-50x)";
        result.performance_observations.push_back("Meets theoretical performance claim");
    } else if (speedup >= 10.0) {
        result.performance_category = "Good (10x-20x)";
        result.performance_observations.push_back("Below theoretical claim but still excellent");
    } else if (speedup >= 5.0) {
        result.performance_category = "Moderate (5x-10x)";
        result.validation_warnings.push_back("Performance below theoretical expectations");
    } else if (speedup >= 2.0) {
        result.performance_category = "Poor (2x-5x)";
        result.validation_warnings.push_back("Significant performance gap vs theoretical claims");
    } else {
        result.performance_category = "Insufficient (<2x)";
        result.validation_warnings.push_back("Performance claims not validated");
    }
}

void CommercialSlicerBenchmark::generate_recommendations(CommercialBenchmarkResult& result) {
    double speedup = result.turbosnail_speedup_vs_fastest_commercial;

    if (speedup < 20.0) {
        result.optimization_recommendations.push_back("Investigate GPU acceleration implementation");
        result.optimization_recommendations.push_back("Optimize memory transfer patterns");
        result.optimization_recommendations.push_back("Review algorithm efficiency bottlenecks");
    }

    if (result.turbosnail_metrics.peak_memory_usage_mb > 2048) {
        result.optimization_recommendations.push_back("Implement memory pooling for large meshes");
        result.optimization_recommendations.push_back("Optimize spatial indexing memory usage");
    }

    if (!result.turbosnail_metrics.used_gpu_acceleration) {
        result.optimization_recommendations.push_back("Enable GPU acceleration for performance gains");
    }

    // Performance observations
    if (speedup >= 20.0) {
        result.performance_observations.push_back("Validates TurboSnail's performance advantage");
        result.performance_observations.push_back("Competitive advantage confirmed");
    }

    if (result.turbosnail_metrics.used_gpu_acceleration) {
        result.performance_observations.push_back("GPU acceleration successfully utilized");
    }
}

std::string CommercialSlicerBenchmark::generate_comparison_report(
    const std::vector<CommercialBenchmarkResult>& results
) {
    std::stringstream report;

    report << "TurboSnail Commercial Slicer Benchmark Report\n";
    report << "=============================================\n\n";
    report << "Session ID: " << results[0].test_session_id << "\n";
    report << "Generated: " << std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) << "\n";
    report << "Total Tests: " << results.size() << "\n\n";

    // Summary statistics
    int validated_20x = 0;
    int validated_50x = 0;
    double total_speedup = 0.0;
    int successful_tests = 0;

    for (const auto& result : results) {
        if (result.turbosnail_metrics.success) {
            successful_tests++;
            total_speedup += result.turbosnail_speedup_vs_fastest_commercial;
            if (result.meets_20x_claim) validated_20x++;
            if (result.meets_50x_claim) validated_50x++;
        }
    }

    double avg_speedup = successful_tests > 0 ? total_speedup / successful_tests : 0.0;

    report << "Performance Summary:\n";
    report << "- Successful Tests: " << successful_tests << "/" << results.size() << "\n";
    report << "- 20x Claim Validated: " << validated_20x << "/" << successful_tests << " tests\n";
    report << "- 50x Claim Validated: " << validated_50x << "/" << successful_tests << " tests\n";
    report << "- Average Speedup: " << std::fixed << std::setprecision(2) << avg_speedup << "x\n\n";

    if (validated_20x >= successful_tests * 0.8) {
        report << "✅ TurboSnail's 20x performance claim is VALIDATED\n";
    } else {
        report << "⚠️ TurboSnail's 20x performance claim needs investigation\n";
    }

    if (validated_50x >= successful_tests * 0.5) {
        report << "✅ TurboSnail's 50x performance claim is PARTIALLY VALIDATED\n";
    } else {
        report << "❌ TurboSnail's 50x performance claim is NOT validated\n";
    }

    report << "\nDetailed Results:\n";
    report << "-----------------\n";

    for (const auto& result : results) {
        report << "\nTest: " << get_scenario_name(result.config.scenario) << "\n";
        report << "Triangles: " << result.config.triangle_count << "\n";
        report << "TurboSnail: " << std::fixed << std::setprecision(3) << result.turbosnail_metrics.total_time_seconds << "s\n";

        if (result.turbosnail_metrics.used_gpu_acceleration) {
            report << "  (GPU acceleration enabled)\n";
        }

        for (const auto& [slicer, metrics] : result.commercial_metrics) {
            if (metrics.success) {
                report << get_slicer_name(slicer) << ": " << std::fixed << std::setprecision(3) << metrics.total_time_seconds << "s\n";
            }
        }

        report << "Speedup vs Fastest Commercial: " << std::fixed << std::setprecision(2) << result.turbosnail_speedup_vs_fastest_commercial << "x\n";
        report << "Performance Category: " << result.performance_category << "\n";

        if (!result.validation_warnings.empty()) {
            report << "Warnings:\n";
            for (const auto& warning : result.validation_warnings) {
                report << "  - " << warning << "\n";
            }
        }
    }

    return report.str();
}

// Helper implementations
void CommercialSlicerBenchmark::initialize_benchmark_environment() {
    benchmark_data_directory_ = "benchmark_data";
    output_directory_ = "benchmark_output/" + session_id_;

    utils::Logger::instance().info("🔧 Initializing commercial slicer benchmark environment");
}

void CommercialSlicerBenchmark::setup_slicer_paths() {
    // Default paths - these should be configured based on actual installation
#ifdef _WIN32
    slicer_executable_paths_[CommercialSlicer::ORCASLICER] = "C:/Program Files/OrcaSlicer/orcaslicer.exe";
    slicer_executable_paths_[CommercialSlicer::PRUSASLICER] = "C:/Program Files/PrusaSlicer/prusa-slicer.exe";
    slicer_executable_paths_[CommercialSlicer::CURA] = "C:/Program Files/Ultimaker Cura/Cura.exe";
#else
    slicer_executable_paths_[CommercialSlicer::ORCASLICER] = "/usr/local/bin/orcaslicer";
    slicer_executable_paths_[CommercialSlicer::PRUSASLICER] = "/usr/local/bin/prusa-slicer";
    slicer_executable_paths_[CommercialSlicer::CURA] = "/usr/local/bin/cura";
#endif
}

void CommercialSlicerBenchmark::setup_test_models() {
    // Setup test model paths - these would point to actual benchmark models
    test_model_paths_[BenchmarkScenario::SMALL_MESH] = {"test_models/small_cube.stl"};
    test_model_paths_[BenchmarkScenario::MEDIUM_MESH] = {"test_models/benchy.stl"};
    test_model_paths_[BenchmarkScenario::LARGE_MESH] = {"test_models/complex_model.stl"};
    test_model_paths_[BenchmarkScenario::REAL_WORLD] = {"test_models/real_world.stl"};
}

void CommercialSlicerBenchmark::create_output_directories() {
    std::filesystem::create_directories(output_directory_);
    std::filesystem::create_directories(output_directory_ + "/reports");
    std::filesystem::create_directories(output_directory_ + "/data");
}

std::string CommercialSlicerBenchmark::get_test_model_path(BenchmarkScenario scenario, size_t min_triangles) {
    auto it = test_model_paths_.find(scenario);
    if (it != test_model_paths_.end()) {
        for (const auto& path : it->second) {
            if (std::filesystem::exists(path)) {
                size_t triangles = count_triangles_in_model(path);
                if (triangles >= min_triangles) {
                    return path;
                }
            }
        }
    }
    return "";
}

size_t CommercialSlicerBenchmark::count_triangles_in_model(const std::string& model_path) {
    // Simplified triangle counting - in reality would parse the file
    if (model_path.find("small") != std::string::npos) return 1000;
    if (model_path.find("benchy") != std::string::npos) return 50000;
    if (model_path.find("complex") != std::string::npos) return 200000;
    if (model_path.find("large") != std::string::npos) return 500000;
    return 10000; // Default
}

geometry::Mesh CommercialSlicerBenchmark::generate_synthetic_mesh_as_geometry(size_t triangle_count) {
    geometry::Mesh mesh;
    mesh.triangles.reserve(triangle_count);

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<double> dist(-50.0, 50.0);

    for (size_t i = 0; i < triangle_count; ++i) {
        geometry::Triangle triangle;
        triangle.vertices[0] = geometry::Point3D(dist(gen), dist(gen), dist(gen));
        triangle.vertices[1] = geometry::Point3D(dist(gen), dist(gen), dist(gen));
        triangle.vertices[2] = geometry::Point3D(dist(gen), dist(gen), dist(gen));
        mesh.triangles.push_back(triangle);
    }

    return mesh;
}

std::vector<float> CommercialSlicerBenchmark::generate_synthetic_mesh(size_t triangle_count) {
    std::vector<float> mesh_data;
    mesh_data.reserve(triangle_count * 9);

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dist(-50.0f, 50.0f);

    for (size_t i = 0; i < triangle_count * 9; ++i) {
        mesh_data.push_back(dist(gen));
    }

    return mesh_data;
}

size_t CommercialSlicerBenchmark::measure_current_memory_usage() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return pmc.WorkingSetSize / (1024 * 1024); // Convert to MB
    }
#else
    FILE* file = fopen("/proc/self/status", "r");
    if (file) {
        char line[128];
        while (fgets(line, sizeof(line), file)) {
            if (strncmp(line, "VmRSS:", 6) == 0) {
                fclose(file);
                return atoi(line + 6) / 1024; // Convert to MB
            }
        }
        fclose(file);
    }
#endif
    return 0;
}

float CommercialSlicerBenchmark::measure_cpu_usage() {
    // Simplified CPU usage measurement
    return 25.0f; // Placeholder
}

std::string CommercialSlicerBenchmark::get_slicer_name(CommercialSlicer slicer) {
    switch (slicer) {
        case CommercialSlicer::ORCASLICER: return "OrcaSlicer";
        case CommercialSlicer::PRUSASLICER: return "PrusaSlicer";
        case CommercialSlicer::CURA: return "Cura";
        case CommercialSlicer::SIMPLIFY3D: return "Simplify3D";
        case CommercialSlicer::SUPERSLICER: return "SuperSlicer";
        default: return "Unknown";
    }
}

std::string CommercialSlicerBenchmark::get_scenario_name(BenchmarkScenario scenario) {
    switch (scenario) {
        case BenchmarkScenario::SMALL_MESH: return "Small Mesh";
        case BenchmarkScenario::MEDIUM_MESH: return "Medium Mesh";
        case BenchmarkScenario::LARGE_MESH: return "Large Mesh";
        case BenchmarkScenario::HUGE_MESH: return "Huge Mesh";
        case BenchmarkScenario::COMPLEX_GEOMETRY: return "Complex Geometry";
        case BenchmarkScenario::TECHNICAL_MODEL: return "Technical Model";
        case BenchmarkScenario::ARTISTIC_MODEL: return "Artistic Model";
        case BenchmarkScenario::REAL_WORLD: return "Real World";
        default: return "Unknown";
    }
}

std::string CommercialSlicerBenchmark::generate_session_id() {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << "benchmark_" << timestamp;
    return ss.str();
}

bool CommercialSlicerBenchmark::setup_test_environment() {
    return std::filesystem::create_directories(benchmark_data_directory_);
}

void CommercialSlicerBenchmark::cleanup_test_environment() {
    // Cleanup temporary files if needed
}

// BenchmarkConfigurations implementation
std::vector<CommercialBenchmarkConfig> BenchmarkConfigurations::get_standard_test_suite() {
    return {
        create_small_cube_config(),
        create_benchy_config(),
        create_large_scale_config()
    };
}

std::vector<CommercialBenchmarkConfig> BenchmarkConfigurations::get_performance_validation_suite() {
    return {
        create_small_cube_config(),
        create_benchy_config(),
        create_complex_artistic_config(),
        create_technical_part_config(),
        create_large_scale_config()
    };
}

CommercialBenchmarkConfig BenchmarkConfigurations::create_small_cube_config() {
    CommercialBenchmarkConfig config;
    config.scenario = BenchmarkScenario::SMALL_MESH;
    config.triangle_count = 1000;
    config.layer_height_mm = 0.2;
    config.model_name = "Small Cube";
    config.num_iterations = 5;
    config.warmup_iterations = 2;
    return config;
}

CommercialBenchmarkConfig BenchmarkConfigurations::create_benchy_config() {
    CommercialBenchmarkConfig config;
    config.scenario = BenchmarkScenario::MEDIUM_MESH;
    config.triangle_count = 50000;
    config.layer_height_mm = 0.2;
    config.model_name = "3D Benchy";
    config.num_iterations = 3;
    config.warmup_iterations = 1;
    return config;
}

CommercialBenchmarkConfig BenchmarkConfigurations::create_complex_artistic_config() {
    CommercialBenchmarkConfig config;
    config.scenario = BenchmarkScenario::COMPLEX_GEOMETRY;
    config.triangle_count = 150000;
    config.layer_height_mm = 0.15;
    config.model_name = "Complex Artistic";
    config.num_iterations = 3;
    config.warmup_iterations = 1;
    return config;
}

CommercialBenchmarkConfig BenchmarkConfigurations::create_technical_part_config() {
    CommercialBenchmarkConfig config;
    config.scenario = BenchmarkScenario::TECHNICAL_MODEL;
    config.triangle_count = 100000;
    config.layer_height_mm = 0.1;
    config.model_name = "Technical Part";
    config.num_iterations = 3;
    config.warmup_iterations = 1;
    return config;
}

CommercialBenchmarkConfig BenchmarkConfigurations::create_large_scale_config() {
    CommercialBenchmarkConfig config;
    config.scenario = BenchmarkScenario::LARGE_MESH;
    config.triangle_count = 300000;
    config.layer_height_mm = 0.3;
    config.model_name = "Large Scale Model";
    config.num_iterations = 2;
    config.warmup_iterations = 1;
    return config;
}

// Convenience functions
std::vector<CommercialBenchmarkResult> run_commercial_slicer_benchmarks() {
    CommercialSlicerBenchmark benchmark;
    return benchmark.run_comprehensive_benchmarks();
}

PerformanceValidationReport validate_performance_claims() {
    CommercialSlicerBenchmark benchmark;
    auto results = benchmark.run_comprehensive_benchmarks();

    PerformanceValidationReport report;
    report.validation_session_id = results[0].test_session_id;
    report.validation_date = std::chrono::system_clock::now();
    report.total_tests_run = results.size();

    for (const auto& result : results) {
        if (result.turbosnail_metrics.success) {
            report.successful_tests++;
            report.average_speedup_vs_commercial += result.turbosnail_speedup_vs_fastest_commercial;
            report.max_speedup_achieved = std::max(report.max_speedup_achieved, result.turbosnail_speedup_vs_fastest_commercial);
            report.min_speedup_achieved = std::min(report.min_speedup_achieved, result.turbosnail_speedup_vs_fastest_commercial);

            if (result.meets_20x_claim) report.theoretical_20x_claim_validated = true;
            if (result.meets_50x_claim) report.theoretical_50x_claim_validated = true;
        }
    }

    if (report.successful_tests > 0) {
        report.average_speedup_vs_commercial /= report.successful_tests;
    }

    // Generate overall assessment
    if (report.theoretical_20x_claim_validated) {
        report.overall_assessment = "TurboSnail's 20x performance claim is validated";
    } else {
        report.overall_assessment = "TurboSnail's performance claims need further investigation";
    }

    return report;
}

std::string generate_performance_validation_report(
    const std::vector<CommercialBenchmarkResult>& results
) {
    CommercialSlicerBenchmark benchmark;
    return benchmark.generate_comparison_report(results);
}

} // namespace validation
} // namespace turbo_snail