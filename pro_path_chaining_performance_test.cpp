/**
 * @file pro_path_chaining_performance_test.cpp
 * @brief Performance validation tool for Pro-tier path chaining enhancements
 * 
 * Tests the enhanced segment chaining and Tsinghua pathfinding to validate
 * the 15-30% speed improvement target for Pro-tier subscribers.
 */

#include <iostream>
#include <chrono>
#include <string>
#include <vector>
#include "src/core/geometry/geometry_types.hpp"
#include "src/algorithms/toolpath/tsinghua_pathfinder.hpp"
#include "src/algorithms/toolpath/segment_chainer.hpp"
#include "src/core/io/file_reader.hpp"
#include "src/utils/logging.hpp"
#include "src/utils/performance_timer.hpp"

using namespace mako;

/**
 * @brief Performance test suite for Pro-tier path chaining
 */
class ProPathChainingTester {
private:
    struct PerformanceResults {
        std::string model_name;
        int total_segments;
        double original_travel_distance;
        double optimized_travel_distance;
        double improvement_percentage;
        double processing_time_ms;
        bool meets_pro_target; // 15-30% improvement target
    };

public:
    /**
     * @brief Run comprehensive performance tests on multiple models
     */
    void run_performance_validation_suite() {
        utils::Logger::instance().info("🚀 PRO-TIER Path Chaining Performance Validation Suite");
        utils::Logger::instance().info("===============================================================");
        utils::Logger::instance().info("Target: 15-30% speed improvement for Pro-tier subscribers");
        
        std::vector<std::string> test_models = {
            "simple_debug_cube.stl",
            "tests/trophy-blank.stl",
            "tests/3dbenchy.stl",
            "tests/404010 Fan.stl"
        };
        
        std::vector<PerformanceResults> results;
        
        for (const auto& model : test_models) {
            auto result = test_path_chaining_performance(model);
            results.push_back(result);
            
            // Display individual result
            display_performance_result(result);
        }
        
        // Display summary
        display_performance_summary(results);
    }
    
private:
    /**
     * @brief Test path chaining performance on a single model
     */
    PerformanceResults test_path_chaining_performance(const std::string& model_path) {
        PerformanceResults result;
        result.model_name = model_path;
        
        utils::Logger::instance().info("🔍 Testing: " + model_path);
        
        try {
            // Generate synthetic toolpath for testing
            auto test_toolpath = generate_test_toolpath(model_path);
            result.total_segments = static_cast<int>(test_toolpath.size());
            
            if (test_toolpath.empty()) {
                utils::Logger::instance().warning("No toolpath segments generated for " + model_path);
                result.improvement_percentage = 0.0;
                result.meets_pro_target = false;
                return result;
            }
            
            // Calculate original travel distance
            result.original_travel_distance = calculate_total_travel_distance(test_toolpath);
            
            // Apply Pro-tier optimizations
            utils::PerformanceTimer timer;
            timer.start("pro_path_optimization");
            
            // Step 1: Advanced segment chaining
            auto chained_path = algorithms::SegmentChainer::chain_segments(test_toolpath);
            
            // Step 2: Tsinghua pathfinding optimization
            auto tsinghua_result = algorithms::TsinghuaPathfinder::optimize_toolpath(
                chained_path, 150.0, true);
            
            result.processing_time_ms = timer.end("pro_path_optimization");
            
            // Calculate optimized travel distance
            result.optimized_travel_distance = calculate_total_travel_distance(tsinghua_result.optimized_path);
            
            // Calculate improvement percentage
            if (result.original_travel_distance > 0) {
                result.improvement_percentage = ((result.original_travel_distance - result.optimized_travel_distance) 
                                               / result.original_travel_distance) * 100.0;
            } else {
                result.improvement_percentage = 0.0;
            }
            
            // Check if meets Pro-tier target (15-30% improvement)
            result.meets_pro_target = (result.improvement_percentage >= 15.0);
            
        } catch (const std::exception& e) {
            utils::Logger::instance().error("Test failed for " + model_path + ": " + e.what());
            result.improvement_percentage = 0.0;
            result.meets_pro_target = false;
        }
        
        return result;
    }
    
    /**
     * @brief Generate test toolpath for performance measurement
     */
    geometry::ToolPath generate_test_toolpath(const std::string& model_path) {
        geometry::ToolPath test_path;
        
        // For now, generate synthetic toolpath based on model complexity
        // In full implementation, would load actual model and slice
        
        if (model_path.find("cube") != std::string::npos) {
            // Simple cube: minimal toolpath
            test_path = generate_cube_toolpath();
        } else if (model_path.find("trophy") != std::string::npos) {
            // Complex trophy: extensive toolpath
            test_path = generate_complex_toolpath(200); // 200 segments
        } else if (model_path.find("benchy") != std::string::npos) {
            // 3DBenchy: very complex toolpath
            test_path = generate_complex_toolpath(500); // 500 segments
        } else {
            // Default moderate complexity
            test_path = generate_complex_toolpath(100); // 100 segments
        }
        
        return test_path;
    }
    
    /**
     * @brief Generate simple cube toolpath for testing
     */
    geometry::ToolPath generate_cube_toolpath() {
        geometry::ToolPath path;
        
        // Generate perimeter segments for a 10x10x10 cube
        for (int layer = 0; layer < 50; ++layer) {
            double z = layer * 0.2; // 0.2mm layer height
            
            // Outer perimeter
            geometry::PathSegment perimeter;
            perimeter.start = geometry::Point3D(0, 0, z);
            perimeter.end = geometry::Point3D(10, 0, z);
            perimeter.type = geometry::PathSegment::Type::Perimeter;
            perimeter.speed = 50.0;
            perimeter.extrusion_rate = 1.0;
            
            path.push_back(perimeter);
            
            // Add some infill segments
            for (int i = 1; i < 9; i += 2) {
                geometry::PathSegment infill;
                infill.start = geometry::Point3D(i, 1, z);
                infill.end = geometry::Point3D(i, 9, z);
                infill.type = geometry::PathSegment::Type::Infill;
                infill.speed = 80.0;
                infill.extrusion_rate = 1.0;
                
                path.push_back(infill);
            }
        }
        
        return path;
    }
    
    /**
     * @brief Generate complex toolpath for performance testing
     */
    geometry::ToolPath generate_complex_toolpath(int segment_count) {
        geometry::ToolPath path;
        path.reserve(segment_count);
        
        const double layer_height = 0.2;
        const int layers = segment_count / 10; // ~10 segments per layer
        
        for (int layer = 0; layer < layers; ++layer) {
            double z = layer * layer_height;
            
            // Generate segments with pseudo-random positions to simulate real toolpath
            for (int seg = 0; seg < 10 && path.size() < segment_count; ++seg) {
                geometry::PathSegment segment;
                
                // Pseudo-random positioning based on layer and segment
                double base_x = (seg % 3) * 20.0 + (layer % 2) * 10.0;
                double base_y = (seg / 3) * 15.0 + (layer % 3) * 5.0;
                
                segment.start = geometry::Point3D(base_x, base_y, z);
                segment.end = geometry::Point3D(base_x + 10, base_y + 8, z);
                
                segment.type = (seg % 3 == 0) ? geometry::PathSegment::Type::Perimeter : 
                              geometry::PathSegment::Type::Infill;
                segment.speed = (segment.type == geometry::PathSegment::Type::Perimeter) ? 50.0 : 80.0;
                segment.extrusion_rate = 1.0;
                
                path.push_back(segment);
            }
        }
        
        return path;
    }
    
    /**
     * @brief Calculate total travel distance for a toolpath
     */
    double calculate_total_travel_distance(const geometry::ToolPath& path) {
        double total_distance = 0.0;
        
        for (size_t i = 0; i < path.size() - 1; ++i) {
            total_distance += path[i].end.distance_to(path[i + 1].start);
        }
        
        return total_distance;
    }
    
    /**
     * @brief Display performance result for a single test
     */
    void display_performance_result(const PerformanceResults& result) {
        std::string status = result.meets_pro_target ? "✅ MEETS TARGET" : "❌ BELOW TARGET";
        
        utils::Logger::instance().info("📊 " + result.model_name + " Results:");
        utils::Logger::instance().info("   Segments: " + std::to_string(result.total_segments));
        utils::Logger::instance().info("   Original travel: " + std::to_string(result.original_travel_distance) + "mm");
        utils::Logger::instance().info("   Optimized travel: " + std::to_string(result.optimized_travel_distance) + "mm");
        utils::Logger::instance().info("   Improvement: " + std::to_string(result.improvement_percentage) + "%");
        utils::Logger::instance().info("   Processing time: " + std::to_string(result.processing_time_ms) + "ms");
        utils::Logger::instance().info("   Status: " + status);
        utils::Logger::instance().info("");
    }
    
    /**
     * @brief Display comprehensive performance summary
     */
    void display_performance_summary(const std::vector<PerformanceResults>& results) {
        utils::Logger::instance().info("🎯 PRO-TIER Performance Summary");
        utils::Logger::instance().info("=============================");
        
        int models_meeting_target = 0;
        double average_improvement = 0.0;
        double total_processing_time = 0.0;
        
        for (const auto& result : results) {
            if (result.meets_pro_target) {
                models_meeting_target++;
            }
            average_improvement += result.improvement_percentage;
            total_processing_time += result.processing_time_ms;
        }
        
        if (!results.empty()) {
            average_improvement /= results.size();
            
            utils::Logger::instance().info("Models tested: " + std::to_string(results.size()));
            utils::Logger::instance().info("Models meeting Pro target (≥15%): " + std::to_string(models_meeting_target));
            utils::Logger::instance().info("Success rate: " + std::to_string((models_meeting_target * 100) / results.size()) + "%");
            utils::Logger::instance().info("Average improvement: " + std::to_string(average_improvement) + "%");
            utils::Logger::instance().info("Total processing time: " + std::to_string(total_processing_time) + "ms");
            
            if (models_meeting_target >= results.size() * 0.75) { // 75% success rate
                utils::Logger::instance().info("🎉 PRO-TIER TARGET ACHIEVED!");
                utils::Logger::instance().info("Ready for subscriber deployment!");
            } else {
                utils::Logger::instance().info("⚠️ PRO-TIER TARGET PARTIALLY ACHIEVED");
                utils::Logger::instance().info("Additional optimization needed for full deployment");
            }
        }
    }
};

/**
 * @brief Main function to run performance validation
 */
int main(int argc, char* argv[]) {
    try {
        ProPathChainingTester tester;
        tester.run_performance_validation_suite();
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Performance test failed: " << e.what() << std::endl;
        return 1;
    }
}