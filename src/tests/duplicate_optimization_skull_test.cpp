#include "../core/optimization/duplicate_model_optimizer.hpp"
#include "../utils/logging.hpp"
#include <iostream>
#include <vector>
#include <chrono>
#include <iomanip>

using namespace mako::optimization;
using namespace mako::geometry;

// Mock skull model generator for testing
Mesh generate_skull_model(double scale_factor) {
    Mesh skull;
    
    // Create a simplified skull-like geometry (for testing purposes)
    // In reality, this would load from an STL file
    
    // Base skull dimensions (50x40x30mm) scaled by factor
    double width = 50.0 * scale_factor;
    double height = 40.0 * scale_factor;  
    double depth = 30.0 * scale_factor;
    
    // Generate vertices for a skull-like shape
    std::vector<Point3D> base_vertices = {
        // Front face vertices
        {0, 0, 0}, {width, 0, 0}, {width, height*0.8, 0}, {width*0.7, height, 0},
        {width*0.3, height, 0}, {0, height*0.8, 0},
        
        // Back face vertices  
        {0, 0, depth}, {width, 0, depth}, {width, height*0.6, depth}, 
        {width*0.8, height*0.8, depth}, {width*0.2, height*0.8, depth}, {0, height*0.6, depth},
        
        // Eye socket vertices
        {width*0.2, height*0.6, depth*0.1}, {width*0.4, height*0.6, depth*0.1},
        {width*0.6, height*0.6, depth*0.1}, {width*0.8, height*0.6, depth*0.1},
        
        // Jaw vertices
        {width*0.1, height*0.2, depth*0.3}, {width*0.9, height*0.2, depth*0.3},
        {width*0.3, height*0.1, depth*0.4}, {width*0.7, height*0.1, depth*0.4}
    };
    
    skull.vertices = base_vertices;
    
    // Generate triangles to form skull-like faces
    std::vector<Triangle> triangles = {
        // Front face triangles
        {0, 1, 5}, {1, 2, 5}, {2, 3, 5}, {3, 4, 5},
        
        // Back face triangles  
        {6, 11, 7}, {7, 11, 8}, {8, 11, 9}, {9, 11, 10},
        
        // Side faces
        {0, 6, 1}, {1, 6, 7}, {1, 7, 2}, {2, 7, 8},
        
        // Eye socket triangles
        {12, 13, 5}, {13, 14, 5}, {14, 15, 5},
        
        // Jaw triangles
        {16, 17, 0}, {17, 18, 0}, {18, 19, 1}
    };
    
    skull.triangles = triangles;
    
    return skull;
}

int main() {
    std::cout << "🎯 MAKO SLICER - DUPLICATE MODEL OPTIMIZATION TEST\\n";
    std::cout << "═══════════════════════════════════════════════════\\n";
    std::cout << "Testing with scaled skull models: 500mm and 375.7mm\\n\\n";
    
    // Initialize the duplicate model optimizer
    DuplicateModelOptimizer optimizer;
    
    // Configure for high-precision detection
    DuplicateOptimizationConfig config;
    config.geometric_tolerance = 0.001;  // 1 micron precision
    config.volume_tolerance = 0.01;      // 1% volume tolerance
    config.allow_fuzzy_matching = true;  // Allow similarity detection
    config.fuzzy_similarity_threshold = 0.95; // 95% similarity threshold
    config.default_strategy = DuplicateStrategy::IDENTICAL_SLICING;
    config.enable_memory_pooling = true;
    config.enable_result_caching = true;
    
    optimizer.set_optimization_config(config);
    
    // Generate test models
    std::cout << "🏗️  Generating test models...\\n";
    
    // Create skull model at 500mm scale (scale factor 10.0)
    Mesh skull_500mm = generate_skull_model(10.0);
    
    // Create skull model at 375.7mm scale (scale factor 7.514)  
    Mesh skull_375_7mm = generate_skull_model(7.514);
    
    // Create model collection
    std::vector<std::pair<std::string, Mesh>> test_models = {
        {"skull_500mm_v1", skull_500mm},
        {"skull_500mm_v2", skull_500mm},  // Exact duplicate
        {"skull_500mm_v3", skull_500mm},  // Another exact duplicate
        {"skull_375.7mm_v1", skull_375_7mm},
        {"skull_375.7mm_v2", skull_375_7mm}, // Exact duplicate of smaller version
        {"skull_500mm_test", skull_500mm},   // Another duplicate for testing
    };
    
    std::cout << "✅ Generated " << test_models.size() << " test models\\n";
    std::cout << "   📏 Skull 500mm: " << skull_500mm.vertices.size() << " vertices, " 
              << skull_500mm.triangles.size() << " triangles\\n";
    std::cout << "   📏 Skull 375.7mm: " << skull_375_7mm.vertices.size() << " vertices, " 
              << skull_375_7mm.triangles.size() << " triangles\\n\\n";
    
    // Generate fingerprints for analysis
    std::cout << "🔍 Generating model fingerprints...\\n";
    
    auto fingerprint_500 = optimizer.generate_model_fingerprint(skull_500mm, "skull_500mm");
    auto fingerprint_375 = optimizer.generate_model_fingerprint(skull_375_7mm, "skull_375.7mm");
    
    std::cout << "📊 Model Analysis:\\n";
    std::cout << "   🦴 Skull 500mm:\\n";
    std::cout << "      Volume: " << std::fixed << std::setprecision(2) << fingerprint_500.total_volume << " mm³\\n";
    std::cout << "      Surface: " << fingerprint_500.surface_area << " mm²\\n";
    std::cout << "      Dimensions: " << fingerprint_500.bbox.max.x - fingerprint_500.bbox.min.x << " x " 
              << fingerprint_500.bbox.max.y - fingerprint_500.bbox.min.y << " x "
              << fingerprint_500.bbox.max.z - fingerprint_500.bbox.min.z << " mm\\n";
    
    std::cout << "   🦴 Skull 375.7mm:\\n";
    std::cout << "      Volume: " << fingerprint_375.total_volume << " mm³\\n";
    std::cout << "      Surface: " << fingerprint_375.surface_area << " mm²\\n";
    std::cout << "      Dimensions: " << fingerprint_375.bbox.max.x - fingerprint_375.bbox.min.x << " x " 
              << fingerprint_375.bbox.max.y - fingerprint_375.bbox.min.y << " x "
              << fingerprint_375.bbox.max.z - fingerprint_375.bbox.min.z << " mm\\n\\n";
    
    // Calculate similarity between the two sizes
    double similarity = optimizer.calculate_model_similarity(fingerprint_500, fingerprint_375);
    std::cout << "🔗 Model Similarity: " << std::fixed << std::setprecision(1) 
              << similarity * 100 << "%\\n\\n";
    
    // Run duplicate detection
    std::cout << "🔍 Running duplicate detection...\\n";
    auto start_time = std::chrono::high_resolution_clock::now();
    
    auto duplicate_groups = optimizer.detect_duplicates(test_models);
    
    auto detection_time = std::chrono::high_resolution_clock::now();
    auto detection_duration = std::chrono::duration_cast<std::chrono::milliseconds>(detection_time - start_time);
    
    std::cout << "⚡ Detection completed in " << detection_duration.count() << "ms\\n";
    std::cout << "📦 Found " << duplicate_groups.size() << " duplicate groups:\\n\\n";
    
    // Analyze results
    for (size_t i = 0; i < duplicate_groups.size(); ++i) {
        const auto& group = duplicate_groups[i];
        std::cout << "📦 Group " << (i+1) << ": " << group.group_id << "\\n";
        std::cout << "   Models: " << group.model_ids.size() << " (" << group.duplicate_count << " duplicates)\\n";
        std::cout << "   Exact Match: " << (group.exact_match ? "Yes" : "No") << "\\n";
        std::cout << "   Similarity: " << std::fixed << std::setprecision(1) << group.similarity_score * 100 << "%\\n";
        std::cout << "   Strategy: " << group.recommended_strategy << "\\n";
        std::cout << "   Time Savings: " << group.estimated_time_savings << "s\\n";
        std::cout << "   Memory Savings: " << group.estimated_memory_savings << "MB\\n";
        std::cout << "   Models in group:\\n";
        for (const auto& model_id : group.model_ids) {
            std::cout << "     • " << model_id << "\\n";
        }
        std::cout << "\\n";
    }
    
    // Run full optimization
    std::cout << "🚀 Running full optimization analysis...\\n";
    
    auto optimization_start = std::chrono::high_resolution_clock::now();
    OptimizationResults results = optimizer.optimize_duplicate_processing(test_models);
    auto optimization_end = std::chrono::high_resolution_clock::now();
    
    auto optimization_duration = std::chrono::duration_cast<std::chrono::milliseconds>(optimization_end - optimization_start);
    
    std::cout << "⚡ Optimization analysis completed in " << optimization_duration.count() << "ms\\n\\n";
    
    // Display comprehensive results
    std::cout << "🎯 OPTIMIZATION RESULTS\\n";
    std::cout << "══════════════════════\\n";
    std::cout << "📊 Models: " << results.total_models << " total, " 
              << results.unique_models << " unique, " << results.total_duplicates << " duplicates\\n";
    std::cout << "📦 Groups: " << results.duplicate_groups.size() << " duplicate groups\\n";
    std::cout << "⏱️  Original Processing Time: " << std::fixed << std::setprecision(1) 
              << results.processing_time_original << "s\\n";
    std::cout << "⚡ Optimized Processing Time: " << results.processing_time_optimized << "s\\n";
    std::cout << "💾 Time Savings: " << results.time_savings << "s (" 
              << std::fixed << std::setprecision(1) 
              << (results.time_savings / results.processing_time_original) * 100 << "% improvement)\\n";
    std::cout << "🧠 Memory Savings: " << results.memory_savings_mb << " MB\\n\\n";
    
    // Strategy breakdown
    std::cout << "📈 STRATEGY USAGE\\n";
    std::cout << "════════════════\\n";
    for (const auto& [strategy, count] : results.strategy_usage) {
        std::string strategy_name;
        switch (strategy) {
            case DuplicateStrategy::IDENTICAL_SLICING:
                strategy_name = "Identical Slicing";
                break;
            case DuplicateStrategy::PER_PART_SLICING:
                strategy_name = "Per-Part Slicing";
                break;
            case DuplicateStrategy::BATCH_OPTIMIZATION:
                strategy_name = "Batch Optimization";
                break;
            case DuplicateStrategy::SELECTIVE_REUSE:
                strategy_name = "Selective Reuse";
                break;
        }
        std::cout << "   " << strategy_name << ": " << count << " groups\\n";
    }
    std::cout << "\\n";
    
    // Test scenario detection
    auto test_scenario = optimizer.detect_test_scenario(duplicate_groups);
    if (test_scenario.is_test_scenario) {
        std::cout << "🧪 TEST SCENARIO DETECTED\\n";
        std::cout << "═══════════════════════\\n";
        std::cout << "Type: " << test_scenario.test_type << "\\n";
        std::cout << "Recommendation: " << test_scenario.recommended_approach << "\\n";
        std::cout << "Variations: ";
        for (const auto& variation : test_scenario.test_variations) {
            std::cout << variation << " ";
        }
        std::cout << "\\n\\n";
    }
    
    // Recommendations
    if (!results.recommendations.empty()) {
        std::cout << "💡 RECOMMENDATIONS\\n";
        std::cout << "══════════════════\\n";
        for (const auto& rec : results.recommendations) {
            std::cout << "   • " << rec << "\\n";
        }
        std::cout << "\\n";
    }
    
    // Performance summary
    std::cout << "⚡ PERFORMANCE SUMMARY\\n";
    std::cout << "════════════════════\\n";
    
    if (results.time_savings > 0) {
        double efficiency_gain = (results.time_savings / results.processing_time_original) * 100;
        std::cout << "✅ OPTIMIZATION SUCCESS!\\n";
        std::cout << "   🏆 Efficiency Gain: " << std::fixed << std::setprecision(1) << efficiency_gain << "%\\n";
        std::cout << "   ⚡ Time Saved: " << duplicate_optimizer_utils::format_time_savings(results.time_savings) << "\\n";
        std::cout << "   🧠 Memory Saved: " << duplicate_optimizer_utils::format_memory_savings(results.memory_savings_mb) << "\\n";
        
        if (efficiency_gain > 50) {
            std::cout << "   🌟 EXCELLENT optimization - Major performance boost!\\n";
        } else if (efficiency_gain > 25) {
            std::cout << "   ✨ GOOD optimization - Significant improvement!\\n";
        } else if (efficiency_gain > 10) {
            std::cout << "   👍 MODERATE optimization - Decent improvement!\\n";
        }
    } else {
        std::cout << "ℹ️  No significant optimization available for this model set.\\n";
        std::cout << "   This typically happens when models are too unique to optimize.\\n";
    }
    
    std::cout << "\\n🎯 TEST COMPLETED SUCCESSFULLY!\\n";
    std::cout << "════════════════════════════════\\n";
    
    return 0;
}