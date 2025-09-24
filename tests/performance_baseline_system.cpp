/**
 * @file performance_baseline_system.cpp
 * @brief Implementation of performance baseline establishment system
 */

#include "performance_baseline_system.hpp"
#include "../engine/slice_engine.hpp"
#include "../engine/gpu_slicer.hpp"
#include "../io/multi_format_loader.hpp"
#include "../slicing/mesh_plane_intersection.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <filesystem>
#include <cmath>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#else
#include <unistd.h>
#include <sys/resource.h>
#endif

namespace turbo_snail {
namespace performance {

PerformanceBaselineSystem::PerformanceBaselineSystem(const BaselineConfig& config)
    : config_(config) {
    initialize_baseline_system();
    session_id_ = generate_session_id();
    create_output_directory();
    log_baseline_configuration();
}

PerformanceBaselineSystem::~PerformanceBaselineSystem() {
    // Cleanup if needed
}

PerformanceBaseline PerformanceBaselineSystem::establish_comprehensive_baselines() {
    auto& logger = utils::Logger::instance();
    logger.info("🚀 Establishing comprehensive performance baselines");
    logger.info("📊 Session ID: " + session_id_);

    PerformanceBaseline baseline;
    baseline.baseline_id = "baseline_" + session_id_;
    baseline.version = "1.0.0";
    baseline.creation_date = std::chrono::system_clock::now();
    baseline.hardware_signature = get_hardware_signature();

    // Get all test cases
    auto test_cases = PerformanceTestCases::get_standard_test_suite();

    logger.info("📋 Running " + std::to_string(test_cases.size()) + " test cases");

    size_t completed_tests = 0;
    for (const auto& test_case : test_cases) {
        if (!test_case.enabled) continue;

        logger.info("🎯 [" + std::to_string(++completed_tests) + "/" + std::to_string(test_cases.size()) +
                   "] Establishing baseline: " + test_case.test_name);

        try {
            // Establish baseline for each triangle count
            for (size_t triangle_count : test_case.triangle_counts) {
                auto operation_baseline = establish_operation_baseline(
                    test_case.test_name,
                    test_case.category,
                    test_case.test_function,
                    triangle_count
                );

                // Store with unique key
                std::string baseline_key = test_case.test_name + "_" + std::to_string(triangle_count);
                baseline.operation_baselines[baseline_key] = operation_baseline;

                // Log immediate results
                logger.info("   ⏱️  " + test_case.test_name + " (" + std::to_string(triangle_count) +
                           " triangles): " + std::to_string(operation_baseline.mean_execution_time_ms) + "ms" +
                           " (" + std::to_string(operation_baseline.triangles_per_second) + " triangles/s)");
            }

        } catch (const std::exception& e) {
            logger.error("❌ Failed to establish baseline for " + test_case.test_name + ": " + e.what());
        }
    }

    // Establish special baselines
    logger.info("🔗 Establishing end-to-end baseline");
    baseline.end_to_end_baseline = establish_end_to_end_baseline(100000);

    logger.info("🔥 Establishing GPU acceleration baseline");
    baseline.gpu_acceleration_baseline = establish_gpu_baseline(100000);

    // Calculate summary statistics
    calculate_summary_statistics(baseline);

    logger.info("✅ Comprehensive baseline establishment completed");
    return baseline;
}

OperationBaseline PerformanceBaselineSystem::establish_operation_baseline(
    const std::string& operation_name,
    OperationCategory category,
    std::function<std::pair<bool, double>(size_t)> operation_func,
    size_t triangle_count
) {
    auto& logger = utils::Logger::instance();

    logger.debug("   Establishing baseline for " + operation_name + " with " +
                std::to_string(triangle_count) + " triangles");

    // Determine appropriate sample count based on execution time
    int sample_count = config_.min_iterations;

    // Warmup iterations
    logger.debug("   Running " + std::to_string(config_.warmup_iterations) + " warmup iterations");
    for (int i = 0; i < config_.warmup_iterations; ++i) {
        auto result = operation_func(triangle_count);
        if (!result.first) {
            logger.warn("   ⚠️ Warmup iteration failed");
        }
    }

    // Execute performance samples
    auto execution_times = execute_performance_samples(
        operation_func, triangle_count, sample_count
    );

    if (execution_times.empty()) {
        logger.error("   ❌ No successful executions for baseline establishment");
        return OperationBaseline();
    }

    // Calculate baseline metrics
    auto baseline = calculate_operation_baseline(
        execution_times, operation_name, category, triangle_count, 100
    );

    // Measure resource usage
    baseline.mean_memory_usage_mb = measure_peak_memory_usage();
    baseline.mean_cpu_usage_percent = measure_cpu_usage();
    baseline.mean_gpu_usage_percent = measure_gpu_usage();
    baseline.memory_efficiency_bytes_per_triangle = measure_memory_efficiency(
        triangle_count, baseline.mean_memory_usage_mb * 1024 * 1024
    );

    // Assess quality metrics
    if (config_.measure_quality_metrics) {
        baseline.geometric_accuracy_score = assess_geometric_accuracy();
        baseline.path_quality_score = assess_path_quality();
    }

    // Set metadata
    baseline.hardware_configuration = get_hardware_signature();
    baseline.test_environment = "TurboSnail Performance Baseline System";
    baseline.baseline_date = std::chrono::system_clock::now();
    baseline.sample_count = execution_times.size();

    logger.debug("   ✅ Baseline established: " + std::to_string(baseline.mean_execution_time_ms) + "ms ± " +
                std::to_string(baseline.std_deviation_ms) + "ms");

    return baseline;
}

OperationBaseline PerformanceBaselineSystem::establish_end_to_end_baseline(size_t triangle_count) {
    auto& logger = utils::Logger::instance();

    logger.debug("   Establishing end-to-end slicing baseline with " +
                std::to_string(triangle_count) + " triangles");

    // End-to-end slicing operation
    auto slicing_operation = [this](size_t triangles) -> std::pair<bool, double> {
        try {
            // Generate test mesh
            auto mesh_data = generate_test_mesh(triangles);
            geometry::Mesh mesh;
            mesh.triangles.reserve(triangles);

            for (size_t i = 0; i < triangles * 9; i += 9) {
                geometry::Triangle triangle;
                triangle.vertices[0] = geometry::Point3D(mesh_data[i], mesh_data[i+1], mesh_data[i+2]);
                triangle.vertices[1] = geometry::Point3D(mesh_data[i+3], mesh_data[i+4], mesh_data[i+5]);
                triangle.vertices[2] = geometry::Point3D(mesh_data[i+6], mesh_data[i+7], mesh_data[i+8]);
                mesh.triangles.push_back(triangle);
            }

            // Setup slicing configuration
            config::PrintConfig print_config;
            print_config.layer_height = 0.2;
            print_config.nozzle_diameter = 0.4;
            print_config.print_speed = 50.0;
            print_config.perimeter_count = 2;
            print_config.infill_density = 0.2;

            // Perform slicing
            engine::SliceEngine slice_engine(engine::create_balanced_slice_config());
            auto start_time = std::chrono::high_resolution_clock::now();

            auto result = slice_engine.slice_mesh(mesh, print_config);

            auto end_time = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration<double>(end_time - start_time);

            return std::make_pair(result.success, duration.count() * 1000.0); // Return in milliseconds

        } catch (const std::exception& e) {
            logger.error("End-to-end slicing failed: " + std::string(e.what()));
            return std::make_pair(false, 0.0);
        }
    };

    return establish_operation_baseline(
        "EndToEndSlicing",
        OperationCategory::END_TO_END_SLICING,
        slicing_operation,
        triangle_count
    );
}

OperationBaseline PerformanceBaselineSystem::establish_gpu_baseline(size_t triangle_count) {
    auto& logger = utils::Logger::instance();

    logger.debug("   Establishing GPU acceleration baseline with " +
                std::to_string(triangle_count) + " triangles");

    // GPU slicing operation
    auto gpu_operation = [this](size_t triangles) -> std::pair<bool, double> {
        try {
            // Generate test mesh
            auto mesh_data = generate_test_mesh(triangles);
            geometry::Mesh mesh;
            mesh.triangles.reserve(triangles);

            for (size_t i = 0; i < triangles * 9; i += 9) {
                geometry::Triangle triangle;
                triangle.vertices[0] = geometry::Point3D(mesh_data[i], mesh_data[i+1], mesh_data[i+2]);
                triangle.vertices[1] = geometry::Point3D(mesh_data[i+3], mesh_data[i+4], mesh_data[i+5]);
                triangle.vertices[2] = geometry::Point3D(mesh_data[i+6], mesh_data[i+7], mesh_data[i+8]);
                mesh.triangles.push_back(triangle);
            }

            // Setup GPU slicer
            gpu::GPUSlicer gpu_slicer(gpu::GPUSlicingConfig());
            if (!gpu_slicer.initialize()) {
                logger.warn("GPU not available, falling back to CPU simulation");
            }

            // Generate layer heights
            std::vector<double> layer_heights;
            for (double z = 0.2; z <= 50.0; z += 0.2) {
                layer_heights.push_back(z);
            }

            // Perform GPU slicing
            auto start_time = std::chrono::high_resolution_clock::now();

            auto gpu_results = gpu_slicer.slice_mesh_gpu(mesh, layer_heights);

            auto end_time = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration<double>(end_time - start_time);

            return std::make_pair(!gpu_results.empty(), duration.count() * 1000.0);

        } catch (const std::exception& e) {
            logger.error("GPU slicing failed: " + std::string(e.what()));
            return std::make_pair(false, 0.0);
        }
    };

    return establish_operation_baseline(
        "GPUAcceleration",
        OperationCategory::GPU_OPERATIONS,
        gpu_operation,
        triangle_count
    );
}

std::vector<double> PerformanceBaselineSystem::execute_performance_samples(
    std::function<std::pair<bool, double>(size_t)> operation_func,
    size_t triangle_count,
    int sample_count
) {
    std::vector<double> execution_times;
    execution_times.reserve(sample_count);

    int successful_executions = 0;
    int max_attempts = sample_count * 2; // Allow for some failures

    for (int attempt = 0; attempt < max_attempts && successful_executions < sample_count; ++attempt) {
        try {
            auto result = operation_func(triangle_count);
            if (result.first && result.second > 0) {
                execution_times.push_back(result.second);
                successful_executions++;
            }
        } catch (const std::exception& e) {
            // Log but continue
            utils::Logger::instance().debug("   Sample execution failed: " + std::string(e.what()));
        }
    }

    return execution_times;
}

OperationBaseline PerformanceBaselineSystem::calculate_operation_baseline(
    const std::vector<double>& execution_times,
    const std::string& operation_name,
    OperationCategory category,
    size_t triangle_count,
    size_t output_size
) {
    OperationBaseline baseline;
    baseline.operation_name = operation_name;
    baseline.category = category;
    baseline.input_size_triangles = triangle_count;
    baseline.output_size_layers = output_size;

    if (execution_times.empty()) {
        return baseline;
    }

    // Remove outliers
    auto filtered_times = remove_outliers(execution_times, config_.outlier_threshold);

    if (filtered_times.empty()) {
        filtered_times = execution_times; // Fallback to original data
    }

    // Calculate basic statistics
    baseline.mean_execution_time_ms = calculate_mean(filtered_times);
    baseline.std_deviation_ms = calculate_std_deviation(filtered_times, baseline.mean_execution_time_ms);
    baseline.min_execution_time_ms = *std::min_element(filtered_times.begin(), filtered_times.end());
    baseline.max_execution_time_ms = *std::max_element(filtered_times.begin(), filtered_times.end());

    // Calculate percentiles
    baseline.percentile_95_ms = calculate_percentile(filtered_times, 95.0);
    baseline.percentile_99_ms = calculate_percentile(filtered_times, 99.0);

    // Calculate throughput metrics
    if (baseline.mean_execution_time_ms > 0) {
        baseline.triangles_per_second = (triangle_count * 1000.0) / baseline.mean_execution_time_ms;
        baseline.layers_per_second = (output_size * 1000.0) / baseline.mean_execution_time_ms;
        baseline.megabytes_per_second = (triangle_count * sizeof(geometry::Triangle) / (1024.0 * 1024.0)) /
                                        (baseline.mean_execution_time_ms / 1000.0);
    }

    // Assume high success rate for baseline establishment
    baseline.success_rate = static_cast<double>(filtered_times.size()) / execution_times.size();

    return baseline;
}

std::vector<double> PerformanceBaselineSystem::remove_outliers(const std::vector<double>& values, double threshold) {
    if (values.size() < 3) return values;

    double mean = calculate_mean(values);
    double variance = 0.0;

    for (double value : values) {
        variance += (value - mean) * (value - mean);
    }

    double stddev = std::sqrt(variance / (values.size() - 1));

    std::vector<double> filtered;
    for (double value : values) {
        if (std::abs(value - mean) <= threshold * stddev) {
            filtered.push_back(value);
        }
    }

    return filtered;
}

double PerformanceBaselineSystem::calculate_percentile(const std::vector<double>& values, double percentile) {
    if (values.empty()) return 0.0;

    std::vector<double> sorted = values;
    std::sort(sorted.begin(), sorted.end());

    double index = (percentile / 100.0) * (sorted.size() - 1);
    size_t lower_index = static_cast<size_t>(std::floor(index));
    size_t upper_index = static_cast<size_t>(std::ceil(index));

    if (lower_index == upper_index) {
        return sorted[lower_index];
    }

    double weight = index - lower_index;
    return sorted[lower_index] * (1 - weight) + sorted[upper_index] * weight;
}

double PerformanceBaselineSystem::calculate_mean(const std::vector<double>& values) {
    if (values.empty()) return 0.0;
    return std::accumulate(values.begin(), values.end(), 0.0) / values.size();
}

double PerformanceBaselineSystem::calculate_std_deviation(const std::vector<double>& values, double mean) {
    if (values.size() < 2) return 0.0;

    double variance = 0.0;
    for (double value : values) {
        variance += (value - mean) * (value - mean);
    }

    return std::sqrt(variance / (values.size() - 1));
}

size_t PerformanceBaselineSystem::measure_peak_memory_usage() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return pmc.PeakWorkingSetSize / (1024 * 1024); // Convert to MB
    }
#else
    FILE* file = fopen("/proc/self/status", "r");
    if (file) {
        char line[128];
        while (fgets(line, sizeof(line), file)) {
            if (strncmp(line, "VmHWM:", 6) == 0) {
                fclose(file);
                return atoi(line + 6) / 1024; // Convert to MB
            }
        }
        fclose(file);
    }
#endif
    return 0;
}

double PerformanceBaselineSystem::measure_cpu_usage() {
    // Simplified CPU usage measurement
    return 30.0; // Placeholder - would use proper system APIs
}

double PerformanceBaselineSystem::measure_gpu_usage() {
    // Simplified GPU usage measurement
    return 0.0; // Placeholder - would use GPU APIs
}

double PerformanceBaselineSystem::measure_memory_efficiency(size_t triangle_count, size_t memory_used_bytes) {
    if (triangle_count == 0) return 0.0;
    return static_cast<double>(memory_used_bytes) / triangle_count;
}

double PerformanceBaselineSystem::assess_geometric_accuracy() {
    // Simplified geometric accuracy assessment
    return 0.95; // Placeholder - would use actual validation
}

double PerformanceBaselineSystem::assess_path_quality() {
    // Simplified path quality assessment
    return 0.90; // Placeholder - would use actual validation
}

std::vector<float> PerformanceBaselineSystem::generate_test_mesh(size_t triangle_count) {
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

bool PerformanceBaselineSystem::save_baseline(
    const PerformanceBaseline& baseline,
    const std::string& output_path
) {
    try {
        std::ofstream out_file(output_path);
        if (!out_file.is_open()) {
            utils::Logger::instance().error("Failed to open baseline file for writing: " + output_path);
            return false;
        }

        // Write baseline data as JSON-like format
        out_file << "{\n";
        out_file << "  \"baseline_id\": \"" << baseline.baseline_id << "\",\n";
        out_file << "  \"version\": \"" << baseline.version << "\",\n";
        out_file << "  \"creation_date\": \"" << std::chrono::system_clock::to_time_t(baseline.creation_date) << "\",\n";
        out_file << "  \"hardware_signature\": \"" << baseline.hardware_signature << "\",\n";
        out_file << "  \"overall_triangles_per_second\": " << baseline.overall_triangles_per_second << ",\n";
        out_file << "  \"overall_memory_efficiency\": " << baseline.overall_memory_efficiency << ",\n";

        // Write operation baselines
        out_file << "  \"operation_baselines\": {\n";
        bool first = true;
        for (const auto& [key, op_baseline] : baseline.operation_baselines) {
            if (!first) out_file << ",\n";
            first = false;

            out_file << "    \"" << key << "\": {\n";
            out_file << "      \"operation_name\": \"" << op_baseline.operation_name << "\",\n";
            out_file << "      \"category\": " << static_cast<int>(op_baseline.category) << ",\n";
            out_file << "      \"input_size_triangles\": " << op_baseline.input_size_triangles << ",\n";
            out_file << "      \"mean_execution_time_ms\": " << op_baseline.mean_execution_time_ms << ",\n";
            out_file << "      \"triangles_per_second\": " << op_baseline.triangles_per_second << ",\n";
            out_file << "      \"memory_usage_mb\": " << op_baseline.mean_memory_usage_mb << ",\n";
            out_file << "      \"sample_count\": " << op_baseline.sample_count << "\n";
            out_file << "    }";
        }
        out_file << "\n  }\n";
        out_file << "}";

        out_file.close();

        utils::Logger::instance().info("✅ Baseline saved to: " + output_path);
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to save baseline: " + std::string(e.what()));
        return false;
    }
}

std::string PerformanceBaselineSystem::generate_baseline_report(const PerformanceBaseline& baseline) {
    std::stringstream report;

    report << "TurboSnail Performance Baseline Report\n";
    report << "====================================\n\n";
    report << "Baseline ID: " << baseline.baseline_id << "\n";
    report << "Version: " << baseline.version << "\n";
    report << "Created: " << std::chrono::system_clock::to_time_t(baseline.creation_date) << "\n";
    report << "Hardware: " << baseline.hardware_signature << "\n\n";

    report << "Overall Performance:\n";
    report << "- Triangles per second: " << std::fixed << std::setprecision(2) << baseline.overall_triangles_per_second << "\n";
    report << "- Memory efficiency: " << baseline.overall_memory_efficiency << " bytes/triangle\n\n";

    report << "Operation Baselines:\n";
    report << "-------------------\n";

    for (const auto& [key, baseline_op] : baseline.operation_baselines) {
        report << "\n" << baseline_op.operation_name << " (" << baseline_op.input_size_triangles << " triangles):\n";
        report << "- Execution time: " << std::fixed << std::setprecision(3) << baseline_op.mean_execution_time_ms << "ms ± " << baseline_op.std_deviation_ms << "ms\n";
        report << "- Throughput: " << baseline_op.triangles_per_second << " triangles/s\n";
        report << "- Memory: " << baseline_op.mean_memory_usage_mb << "MB\n";
        report << "- Success rate: " << (baseline_op.success_rate * 100) << "%\n";
    }

    return report.str();
}

std::string PerformanceBaselineSystem::get_hardware_signature() const {
    std::stringstream signature;
    signature << "CPU:" << std::thread::hardware_concurrency() << "cores";

#ifdef _WIN32
    SYSTEM_INFO sysinfo;
    GetSystemInfo(&sysinfo);
    signature << "_RAM:" << (sysinfo.dwTotalPhys / (1024 * 1024 * 1024)) << "GB";
#else
    signature << "_RAM:" << (sysconf(_SC_PHYS_PAGES) * sysconf(_SC_PAGE_SIZE) / (1024 * 1024 * 1024)) << "GB";
#endif

    return signature.str();
}

void PerformanceBaselineSystem::initialize_baseline_system() {
    utils::Logger::instance().info("🔧 Initializing performance baseline system");
}

void PerformanceBaselineSystem::log_baseline_configuration() {
    auto& logger = utils::Logger::instance();
    logger.info("⚙️ Baseline Configuration:");
    logger.info("   - Min iterations: " + std::to_string(config_.min_iterations));
    logger.info("   - Max iterations: " + std::to_string(config_.max_iterations));
    logger.info("   - Warmup iterations: " + std::to_string(config_.warmup_iterations));
    logger.info("   - Confidence level: " + std::to_string(config_.confidence_level * 100) + "%");
    logger.info("   - Test triangle counts: " + std::to_string(config_.test_triangle_counts.size()) + " sizes");
}

bool PerformanceBaselineSystem::create_output_directory() {
    return std::filesystem::create_directories(config_.output_directory);
}

std::string PerformanceBaselineSystem::generate_session_id() {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << "baseline_" << timestamp;
    return ss.str();
}

void PerformanceBaselineSystem::calculate_summary_statistics(PerformanceBaseline& baseline) {
    if (baseline.operation_baselines.empty()) return;

    double total_triangles_per_second = 0.0;
    double total_memory_efficiency = 0.0;
    int count = 0;

    // Category-wise summaries
    std::map<OperationCategory, std::vector<double>> category_performance;

    for (const auto& [key, op_baseline] : baseline.operation_baselines) {
        if (op_baseline.triangles_per_second > 0) {
            total_triangles_per_second += op_baseline.triangles_per_second;
            total_memory_efficiency += op_baseline.memory_efficiency_bytes_per_triangle;
            count++;

            category_performance[op_baseline.category].push_back(op_baseline.triangles_per_second);
        }
    }

    baseline.overall_triangles_per_second = count > 0 ? total_triangles_per_second / count : 0.0;
    baseline.overall_memory_efficiency = count > 0 ? total_memory_efficiency / count : 0.0;

    // Calculate category summaries
    for (const auto& [category, performances] : category_performance) {
        if (!performances.empty()) {
            double avg_performance = calculate_mean(performances);
            baseline.category_performance_summary[category] = avg_performance;
        }
    }
}

// PerformanceTestCases implementation
std::vector<PerformanceTestCase> PerformanceTestCases::get_standard_test_suite() {
    return {
        create_mesh_loading_test(),
        create_intersection_calculation_test(),
        create_layer_generation_test(),
        create_perimeter_generation_test(),
        create_complete_pipeline_test()
    };
}

PerformanceTestCase PerformanceTestCases::create_mesh_loading_test() {
    PerformanceTestCase test;
    test.test_name = "MeshLoading";
    test.category = OperationCategory::MESH_LOADING;
    test.triangle_counts = {1000, 10000, 50000, 100000};
    test.description = "Mesh file loading and parsing performance";
    test.enabled = true;

    test.test_function = [](size_t triangles) -> std::pair<bool, double> {
        try {
            // Generate test mesh data
            std::vector<float> mesh_data;
            mesh_data.reserve(triangles * 9);

            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_real_distribution<float> dist(-50.0f, 50.0f);

            for (size_t i = 0; i < triangles * 9; ++i) {
                mesh_data.push_back(dist(gen));
            }

            auto start_time = std::chrono::high_resolution_clock::now();

            // Simulate mesh loading (in reality would load from file)
            geometry::Mesh mesh;
            mesh.triangles.reserve(triangles);

            for (size_t i = 0; i < triangles * 9; i += 9) {
                geometry::Triangle triangle;
                triangle.vertices[0] = geometry::Point3D(mesh_data[i], mesh_data[i+1], mesh_data[i+2]);
                triangle.vertices[1] = geometry::Point3D(mesh_data[i+3], mesh_data[i+4], mesh_data[i+5]);
                triangle.vertices[2] = geometry::Point3D(mesh_data[i+6], mesh_data[i+7], mesh_data[i+8]);
                mesh.triangles.push_back(triangle);
            }

            auto end_time = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration<double>(end_time - start_time);

            return std::make_pair(true, duration.count() * 1000.0);

        } catch (const std::exception& e) {
            return std::make_pair(false, 0.0);
        }
    };

    return test;
}

PerformanceTestCase PerformanceTestCases::create_intersection_calculation_test() {
    PerformanceTestCase test;
    test.test_name = "IntersectionCalculation";
    test.category = OperationCategory::INTERSECTION_CALCULATION;
    test.triangle_counts = {10000, 50000, 100000, 200000};
    test.description = "Triangle-plane intersection algorithm performance";
    test.enabled = true;

    test.test_function = [](size_t triangles) -> std::pair<bool, double> {
        try {
            // Generate test mesh
            geometry::Mesh mesh;
            mesh.triangles.reserve(triangles);

            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_real_distribution<double> dist(-50.0, 50.0);

            for (size_t i = 0; i < triangles; ++i) {
                geometry::Triangle triangle;
                triangle.vertices[0] = geometry::Point3D(dist(gen), dist(gen), dist(gen));
                triangle.vertices[1] = geometry::Point3D(dist(gen), dist(gen), dist(gen));
                triangle.vertices[2] = geometry::Point3D(dist(gen), dist(gen), dist(gen));
                mesh.triangles.push_back(triangle);
            }

            // Setup intersection parameters
            geometry::IntersectionParameters params;
            params.use_spatial_acceleration = true;
            params.parallel_processing = true;

            geometry::MeshPlaneIntersector intersector;
            auto start_time = std::chrono::high_resolution_clock::now();

            auto result = intersector.intersect_mesh(mesh, 10.0, params);

            auto end_time = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration<double>(end_time - start_time);

            return std::make_pair(result.success, duration.count() * 1000.0);

        } catch (const std::exception& e) {
            return std::make_pair(false, 0.0);
        }
    };

    return test;
}

PerformanceTestCase PerformanceTestCases::create_layer_generation_test() {
    PerformanceTestCase test;
    test.test_name = "LayerGeneration";
    test.category = OperationCategory::LAYER_GENERATION;
    test.triangle_counts = {10000, 50000, 100000};
    test.description = "Layer height calculation and generation performance";
    test.enabled = true;

    test.test_function = [](size_t triangles) -> std::pair<bool, double> {
        try {
            // Simplified layer generation test
            auto start_time = std::chrono::high_resolution_clock::now();

            std::vector<double> layer_heights;
            for (double z = 0.2; z <= 50.0; z += 0.2) {
                layer_heights.push_back(z);
            }

            // Simulate layer generation work
            std::this_thread::sleep_for(std::chrono::microseconds(static_cast<int>(triangles * 0.1)));

            auto end_time = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration<double>(end_time - start_time);

            return std::make_pair(true, duration.count() * 1000.0);

        } catch (const std::exception& e) {
            return std::make_pair(false, 0.0);
        }
    };

    return test;
}

PerformanceTestCase PerformanceTestCases::create_complete_pipeline_test() {
    PerformanceTestCase test;
    test.test_name = "CompletePipeline";
    test.category = OperationCategory::END_TO_END_SLICING;
    test.triangle_counts = {10000, 50000, 100000};
    test.description = "Complete end-to-end slicing pipeline performance";
    test.enabled = true;

    test.test_function = [](size_t triangles) -> std::pair<bool, double> {
        try {
            // Generate test mesh
            geometry::Mesh mesh;
            mesh.triangles.reserve(triangles);

            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_real_distribution<double> dist(-50.0, 50.0);

            for (size_t i = 0; i < triangles; ++i) {
                geometry::Triangle triangle;
                triangle.vertices[0] = geometry::Point3D(dist(gen), dist(gen), dist(gen));
                triangle.vertices[1] = geometry::Point3D(dist(gen), dist(gen), dist(gen));
                triangle.vertices[2] = geometry::Point3D(dist(gen), dist(gen), dist(gen));
                mesh.triangles.push_back(triangle);
            }

            // Complete slicing pipeline
            config::PrintConfig print_config;
            print_config.layer_height = 0.2;
            print_config.nozzle_diameter = 0.4;
            print_config.print_speed = 50.0;

            engine::SliceEngine slice_engine(engine::create_balanced_slice_config());
            auto start_time = std::chrono::high_resolution_clock::now();

            auto result = slice_engine.slice_mesh(mesh, print_config);

            auto end_time = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration<double>(end_time - start_time);

            return std::make_pair(result.success, duration.count() * 1000.0);

        } catch (const std::exception& e) {
            return std::make_pair(false, 0.0);
        }
    };

    return test;
}

// Convenience functions
PerformanceBaseline establish_performance_baselines() {
    PerformanceBaselineSystem system;
    return system.establish_comprehensive_baselines();
}

} // namespace performance
} // namespace turbo_snail