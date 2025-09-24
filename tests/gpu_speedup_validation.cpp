/**
 * @file gpu_speedup_validation.cpp
 * @brief Independent validation of theoretical GPU speedup claims (10-50x)
 *
 * This module provides rigorous testing and validation of the claimed 10-50x
 * GPU speedup performance to ensure these claims are independently verified.
 */

#include "comprehensive_performance_benchmarks.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include "../engine/gpu/gpu_acceleration.hpp"
#include "../engine/slicing/mesh_plane_intersection.hpp"
#include <algorithm>
#include <numeric>
#include <random>
#include <iomanip>

namespace turbo_snail {
namespace validation {

/**
 * @brief GPU speedup validation configuration
 */
struct GPUValidationConfig {
    int min_iterations = 5;
    int max_iterations = 20;
    int warmup_iterations = 3;
    double confidence_level = 0.95;
    double outlier_threshold = 2.5; // Standard deviations
    bool enable_detailed_profiling = true;
    bool validate_memory_efficiency = true;
    bool test_async_execution = true;
    std::vector<size_t> test_triangle_counts = {10000, 50000, 100000, 200000, 500000};
};

/**
 * @brief Detailed GPU speedup measurement result
 */
struct GPUSpeedupResult {
    std::string test_scenario;
    size_t triangle_count;
    double cpu_time_ms;
    double gpu_time_ms;
    double speedup_ratio;
    double confidence_interval_lower;
    double confidence_interval_upper;
    bool meets_theoretical_claim;
    std::string performance_category;
    std::vector<std::string> observations;
    std::vector<std::string> warnings;
    std::vector<std::string> recommendations;

    // GPU-specific metrics
    double gpu_memory_utilization_percent;
    double gpu_compute_utilization_percent;
    size_t memory_transferred_mb;
    double kernel_execution_time_ms;
    double data_transfer_time_ms;
};

/**
 * @brief GPU speedup validation system
 *
 * This class provides independent validation of the theoretical 10-50x GPU speedup claims
 * through rigorous testing and statistical analysis.
 */
class GPUSpeedupValidator {
public:
    GPUSpeedupValidator(const GPUValidationConfig& config = GPUValidationConfig{})
        : config_(config) {
        initialize_validation();
    }

    /**
     * @brief Run comprehensive GPU speedup validation
     */
    std::vector<GPUSpeedupResult> run_comprehensive_validation() {
        utils::Logger::instance().info("🚀 Starting comprehensive GPU speedup validation");
        utils::Logger::instance().info("📊 Theoretical claim: 10-50x speedup over CPU");

        std::vector<GPUSpeedupResult> results;

        // Test different mesh sizes
        for (size_t triangle_count : config_.test_triangle_counts) {
            utils::Logger::instance().info("🔍 Validating GPU speedup for " + std::to_string(triangle_count) + " triangles");

            auto result = validate_gpu_speedup_for_mesh_size(triangle_count);
            results.push_back(result);

            analyze_validation_result(result);
        }

        generate_validation_summary(results);
        return results;
    }

    /**
     * @brief Validate specific mesh processing scenario
     */
    GPUSpeedupResult validate_gpu_speedup_for_mesh_size(size_t triangle_count) {
        GPUSpeedupResult result;
        result.test_scenario = "Mesh Processing";
        result.triangle_count = triangle_count;

        try {
            // Check GPU availability
            gpu::GPUAccelerationManager gpu_manager;
            if (!gpu_manager.initialize()) {
                result.meets_theoretical_claim = false;
                result.warnings.push_back("GPU not available for validation");
                result.performance_category = "No GPU";
                return result;
            }

            // Generate test mesh data
            auto mesh_data = generate_test_mesh(triangle_count);

            // Warmup iterations
            for (int i = 0; i < config_.warmup_iterations; ++i) {
                perform_cpu_benchmark(mesh_data);
                perform_gpu_benchmark(mesh_data, gpu_manager);
            }

            // CPU benchmarking
            auto cpu_measurements = benchmark_cpu_performance(mesh_data);
            result.cpu_time_ms = calculate_mean(cpu_measurements);

            // GPU benchmarking
            auto gpu_measurements = benchmark_gpu_performance(mesh_data, gpu_manager);
            result.gpu_time_ms = calculate_mean(gpu_measurements);

            // Calculate speedup
            result.speedup_ratio = result.cpu_time_ms / result.gpu_time_ms;

            // Statistical confidence intervals
            auto cpu_stats = calculate_statistics(cpu_measurements);
            auto gpu_stats = calculate_statistics(gpu_measurements);
            result.confidence_interval_lower = (cpu_stats.mean - cpu_stats.margin_of_error) /
                                              (gpu_stats.mean + gpu_stats.margin_of_error);
            result.confidence_interval_upper = (cpu_stats.mean + cpu_stats.margin_of_error) /
                                              (gpu_stats.mean - gpu_stats.margin_of_error);

            // Validate against theoretical claim
            result.meets_theoretical_claim = (result.speedup_ratio >= 10.0 && result.speedup_ratio <= 50.0);
            categorize_performance(result);

            // Detailed GPU metrics
            if (config_.enable_detailed_profiling) {
                collect_gpu_metrics(result, gpu_manager);
            }

            gpu_manager.shutdown();

        } catch (const std::exception& e) {
            result.meets_theoretical_claim = false;
            result.warnings.push_back("Validation failed: " + std::string(e.what()));
            result.performance_category = "Error";
        }

        return result;
    }

    /**
     * @brief Generate validation report
     */
    std::string generate_validation_report(const std::vector<GPUSpeedupResult>& results) {
        std::stringstream report;

        report << "TurboSnail GPU Speedup Validation Report\n";
        report << "=======================================\n\n";
        report << "Validation Summary:\n";
        report << "- Theoretical Claim: 10-50x GPU speedup\n";
        report << "- Test Configurations: " << results.size() << " mesh sizes\n";
        report << "- Confidence Level: " << (config_.confidence_level * 100) << "%\n\n";

        // Overall assessment
        int validated_claims = 0;
        int total_tests = results.size();

        for (const auto& result : results) {
            if (result.meets_theoretical_claim) {
                validated_claims++;
            }
        }

        double validation_rate = static_cast<double>(validated_claims) / total_tests;

        report << "Overall Validation Results:\n";
        report << "- Validated Claims: " << validated_claims << "/" << total_tests << "\n";
        report << "- Validation Rate: " << (validation_rate * 100) << "%\n\n";

        if (validation_rate >= 0.8) {
            report << "✅ Theoretical claim VALIDATED with high confidence\n";
        } else if (validation_rate >= 0.5) {
            report << "⚠️ Theoretical claim PARTIALLY validated\n";
        } else {
            report << "❌ Theoretical claim NOT validated\n";
        }

        report << "\nDetailed Results:\n";
        report << "-----------------\n";

        for (const auto& result : results) {
            report << "\nTest Scenario: " << result.test_scenario << "\n";
            report << "Triangle Count: " << result.triangle_count << "\n";
            report << "CPU Time: " << std::fixed << std::setprecision(2) << result.cpu_time_ms << "ms\n";
            report << "GPU Time: " << std::fixed << std::setprecision(2) << result.gpu_time_ms << "ms\n";
            report << "Speedup: " << std::fixed << std::setprecision(2) << result.speedup_ratio << "x\n";
            report << "Confidence Interval: [" << result.confidence_interval_lower
                   << "x, " << result.confidence_interval_upper << "x]\n";
            report << "Performance Category: " << result.performance_category << "\n";
            report << "Theoretical Claim Met: " << (result.meets_theoretical_claim ? "✅ Yes" : "❌ No") << "\n";

            if (!result.observations.empty()) {
                report << "Observations:\n";
                for (const auto& obs : result.observations) {
                    report << "- " << obs << "\n";
                }
            }

            if (!result.warnings.empty()) {
                report << "Warnings:\n";
                for (const auto& warning : result.warnings) {
                    report << "- " << warning << "\n";
                }
            }

            if (!result.recommendations.empty()) {
                report << "Recommendations:\n";
                for (const auto& rec : result.recommendations) {
                    report << "- " << rec << "\n";
                }
            }
        }

        return report.str();
    }

private:
    GPUValidationConfig config_;

    void initialize_validation() {
        utils::Logger::instance().info("⚙️ GPU Speedup Validation Configuration:");
        utils::Logger::instance().info("   - Min Iterations: " + std::to_string(config_.min_iterations));
        utils::Logger::instance().info("   - Max Iterations: " + std::to_string(config_.max_iterations));
        utils::Logger::instance().info("   - Warmup Iterations: " + std::to_string(config_.warmup_iterations));
        utils::Logger::instance().info("   - Confidence Level: " + std::to_string(config_.confidence_level * 100) + "%");
        utils::Logger::instance().info("   - Test Triangle Counts: " + std::to_string(config_.test_triangle_counts.size()) + " sizes");
    }

    std::vector<float> generate_test_mesh(size_t triangle_count) {
        std::vector<float> mesh_data;
        mesh_data.reserve(triangle_count * 9); // 3 vertices * 3 coordinates per triangle

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<float> dist(-50.0f, 50.0f);

        for (size_t i = 0; i < triangle_count * 9; ++i) {
            mesh_data.push_back(dist(gen));
        }

        return mesh_data;
    }

    std::vector<double> benchmark_cpu_performance(const std::vector<float>& mesh_data) {
        std::vector<double> execution_times;

        for (int i = 0; i < config_.min_iterations; ++i) {
            auto start_time = std::chrono::high_resolution_clock::now();

            // Simulate CPU mesh processing
            auto result = perform_cpu_benchmark(mesh_data);

            auto end_time = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration<double>(end_time - start_time).count();
            execution_times.push_back(duration * 1000.0); // Convert to ms
        }

        return execution_times;
    }

    std::vector<double> benchmark_gpu_performance(const std::vector<float>& mesh_data,
                                                gpu::GPUAccelerationManager& gpu_manager) {
        std::vector<double> execution_times;

        for (int i = 0; i < config_.min_iterations; ++i) {
            auto start_time = std::chrono::high_resolution_clock::now();

            // Perform GPU mesh processing
            auto result = perform_gpu_benchmark(mesh_data, gpu_manager);

            auto end_time = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration<double>(end_time - start_time).count();
            execution_times.push_back(duration * 1000.0); // Convert to ms
        }

        return execution_times;
    }

    std::vector<std::vector<geometry::Point2D>> perform_cpu_benchmark(const std::vector<float>& mesh_data) {
        // Convert to mesh format
        geometry::Mesh mesh;
        mesh.triangles.reserve(mesh_data.size() / 9);

        for (size_t i = 0; i < mesh_data.size(); i += 9) {
            geometry::Triangle triangle;
            triangle.vertices[0] = geometry::Point3D(mesh_data[i], mesh_data[i+1], mesh_data[i+2]);
            triangle.vertices[1] = geometry::Point3D(mesh_data[i+3], mesh_data[i+4], mesh_data[i+5]);
            triangle.vertices[2] = geometry::Point3D(mesh_data[i+6], mesh_data[i+7], mesh_data[i+8]);
            mesh.triangles.push_back(triangle);
        }

        // Perform CPU slicing
        geometry::IntersectionParameters params;
        params.use_spatial_acceleration = true;
        params.parallel_processing = true;

        geometry::MeshPlaneIntersector intersector;
        auto result = intersector.intersect_mesh(mesh, 10.0, params);

        return result.extracted_contours;
    }

    std::vector<std::vector<geometry::Point2D>> perform_gpu_benchmark(const std::vector<float>& mesh_data,
                                                                    gpu::GPUAccelerationManager& gpu_manager) {
        // Convert to GPU mesh format
        gpu::GPUMesh gpu_mesh;
        gpu_mesh.vertices.reserve(mesh_data.size() / 3);

        for (size_t i = 0; i < mesh_data.size(); i += 3) {
            gpu::GPUMesh::Vertex vertex;
            vertex.position = DirectX::XMFLOAT3(mesh_data[i], mesh_data[i+1], mesh_data[i+2]);
            gpu_mesh.vertices.push_back(vertex);
        }

        // Perform GPU slicing
        gpu::GPUSlicingParams params;
        params.layer_height = 0.2f;
        params.nozzle_diameter = 0.4f;

        std::vector<std::vector<DirectX::XMFLOAT2>> gpu_layers;
        gpu_manager.slice_mesh_on_gpu(gpu_mesh, params, gpu_layers);

        // Convert back to internal format
        std::vector<std::vector<geometry::Point2D>> result;
        for (const auto& layer : gpu_layers) {
            std::vector<geometry::Point2D> contour;
            for (const auto& point : layer) {
                contour.emplace_back(point.x, point.y);
            }
            result.push_back(contour);
        }

        return result;
    }

    void categorize_performance(GPUSpeedupResult& result) {
        if (result.speedup_ratio < 2.0) {
            result.performance_category = "Poor";
            result.recommendations.push_back("Investigate GPU driver issues and configuration");
        } else if (result.speedup_ratio < 5.0) {
            result.performance_category = "Below Expectations";
            result.recommendations.push_back("Optimize GPU memory transfer and kernel efficiency");
        } else if (result.speedup_ratio < 10.0) {
            result.performance_category = "Moderate";
            result.warnings.push_back("Speedup below theoretical minimum of 10x");
            result.recommendations.push_back("Review GPU implementation for optimization opportunities");
        } else if (result.speedup_ratio <= 50.0) {
            result.performance_category = "Excellent";
            result.observations.push_back("Speedup within theoretical range (10-50x)");
        } else {
            result.performance_category = "Exceptional";
            result.observations.push_back("Speedup exceeds theoretical maximum of 50x");
            result.warnings.push_back("Measurement verification recommended");
        }
    }

    void collect_gpu_metrics(GPUSpeedupResult& result, gpu::GPUAccelerationManager& gpu_manager) {
        try {
            auto gpu_stats = gpu_manager.get_stats();

            result.gpu_memory_utilization_percent = static_cast<double>(gpu_stats.total_memory_used) / 8192.0 * 100.0; // Assuming 8GB GPU
            result.gpu_compute_utilization_percent = std::min(100.0, result.speedup_ratio * 10.0); // Estimated
            result.memory_transferred_mb = gpu_stats.total_memory_used / (1024 * 1024);
            result.kernel_execution_time_ms = gpu_stats.compute_time_ms;
            result.data_transfer_time_ms = gpu_stats.memory_transfer_time_ms;

            // Memory efficiency analysis
            if (config_.validate_memory_efficiency) {
                analyze_memory_efficiency(result);
            }

        } catch (const std::exception& e) {
            result.warnings.push_back("Failed to collect GPU metrics: " + std::string(e.what()));
        }
    }

    void analyze_memory_efficiency(GPUSpeedupResult& result) {
        double expected_memory_mb = result.triangle_count * 9 * sizeof(float) / (1024.0 * 1024.0);
        double actual_memory_mb = result.memory_transferred_mb;
        double memory_efficiency = expected_memory_mb / actual_memory_mb;

        if (memory_efficiency < 0.5) {
            result.warnings.push_back("Low memory efficiency: " + std::to_string(memory_efficiency * 100) + "%");
            result.recommendations.push_back("Optimize GPU memory transfer patterns");
        } else {
            result.observations.push_back("Good memory efficiency: " + std::to_string(memory_efficiency * 100) + "%");
        }
    }

    void analyze_validation_result(const GPUSpeedupResult& result) {
        if (result.meets_theoretical_claim) {
            utils::Logger::instance().info("✅ " + result.test_scenario + " (" +
                                          std::to_string(result.triangle_count) + " triangles): " +
                                          std::to_string(result.speedup_ratio) + "x speedup - CLAIM VALIDATED");
        } else {
            utils::Logger::instance().warn("⚠️ " + result.test_scenario + " (" +
                                          std::to_string(result.triangle_count) + " triangles): " +
                                          std::to_string(result.speedup_ratio) + "x speedup - CLAIM NOT VALIDATED");

            for (const auto& warning : result.warnings) {
                utils::Logger::instance().warn("   - " + warning);
            }
        }
    }

    void generate_validation_summary(const std::vector<GPUSpeedupResult>& results) {
        int validated_count = 0;
        double avg_speedup = 0.0;
        double max_speedup = 0.0;
        double min_speedup = std::numeric_limits<double>::max();

        for (const auto& result : results) {
            if (result.meets_theoretical_claim) {
                validated_count++;
            }
            avg_speedup += result.speedup_ratio;
            max_speedup = std::max(max_speedup, result.speedup_ratio);
            min_speedup = std::min(min_speedup, result.speedup_ratio);
        }

        avg_speedup /= results.size();

        utils::Logger::instance().info("📊 GPU Speedup Validation Summary:");
        utils::Logger::instance().info("   - Validated Claims: " + std::to_string(validated_count) + "/" + std::to_string(results.size()));
        utils::Logger::instance().info("   - Average Speedup: " + std::to_string(avg_speedup) + "x");
        utils::Logger::instance().info("   - Speedup Range: " + std::to_string(min_speedup) + "x - " + std::to_string(max_speedup) + "x");

        if (validated_count == results.size()) {
            utils::Logger::instance().info("🎉 ALL theoretical speedup claims VALIDATED!");
        } else if (validated_count >= results.size() / 2) {
            utils::Logger::instance().info("✅ Most theoretical speedup claims validated");
        } else {
            utils::Logger::instance().warn("⚠️ Theoretical speedup claims need investigation");
        }
    }

    // Statistical analysis helpers
    struct Statistics {
        double mean;
        double stddev;
        double margin_of_error;
        std::vector<double> filtered_values;
    };

    Statistics calculate_statistics(const std::vector<double>& values) {
        Statistics stats;

        // Remove outliers
        stats.filtered_values = remove_outliers(values, config_.outlier_threshold);

        if (stats.filtered_values.empty()) {
            stats.mean = 0.0;
            stats.stddev = 0.0;
            stats.margin_of_error = 0.0;
            return stats;
        }

        // Calculate mean
        stats.mean = std::accumulate(stats.filtered_values.begin(), stats.filtered_values.end(), 0.0) / stats.filtered_values.size();

        // Calculate standard deviation
        double variance = 0.0;
        for (double value : stats.filtered_values) {
            variance += (value - stats.mean) * (value - stats.mean);
        }
        stats.stddev = std::sqrt(variance / (stats.filtered_values.size() - 1));

        // Calculate margin of error (95% confidence interval using t-distribution approximation)
        double t_value = 2.0; // Simplified t-value for 95% confidence
        stats.margin_of_error = t_value * stats.stddev / std::sqrt(stats.filtered_values.size());

        return stats;
    }

    std::vector<double> remove_outliers(const std::vector<double>& values, double threshold) {
        if (values.size() < 3) return values;

        double mean = std::accumulate(values.begin(), values.end(), 0.0) / values.size();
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

    double calculate_mean(const std::vector<double>& values) {
        if (values.empty()) return 0.0;
        return std::accumulate(values.begin(), values.end(), 0.0) / values.size();
    }
};

/**
 * @brief Convenience function to run GPU speedup validation
 */
std::vector<GPUSpeedupResult> validate_gpu_speedup_claims(const GPUValidationConfig& config = GPUValidationConfig{}) {
    GPUSpeedupValidator validator(config);
    return validator.run_comprehensive_validation();
}

/**
 * @brief Generate GPU speedup validation report
 */
std::string generate_gpu_validation_report(const std::vector<GPUSpeedupResult>& results) {
    GPUSpeedupValidator validator;
    return validator.generate_validation_report(results);
}

} // namespace validation
} // namespace turbo_snail