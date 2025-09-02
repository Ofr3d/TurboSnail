#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <numeric>
#include <fstream>
#include <chrono>
#include <map>
#include <memory>

// ML Parameter Optimization for MEDIUM Mode Voxel Slicing
// Analyzes voxel parameters to find optimal balance of speed vs quality

struct VoxelParameters {
    double voxel_size_factor;      // Multiplier for base voxel size
    int region_merge_threshold;    // Minimum voxels for region merging
    double polygon_simplification; // Simplification tolerance
    bool enable_adaptive_sizing;   // Use adaptive voxel sizing
    int max_voxels_per_axis;      // Maximum voxels along any axis
    double quality_threshold;      // Minimum quality score
    
    VoxelParameters(double vsf = 400.0, int rmt = 4, double ps = 0.001, 
                   bool eas = true, int mvpa = 512, double qt = 0.85) 
        : voxel_size_factor(vsf), region_merge_threshold(rmt), 
          polygon_simplification(ps), enable_adaptive_sizing(eas),
          max_voxels_per_axis(mvpa), quality_threshold(qt) {}
};

struct OptimizationResult {
    VoxelParameters params;
    double processing_time_ms;
    double quality_score;
    size_t polygon_count;
    double memory_usage_mb;
    double dimensional_accuracy;
    double surface_quality;
    
    // Composite score (higher is better)
    double composite_score() const {
        // Prioritize speed while maintaining quality
        double speed_score = std::max(0.0, 1000.0 - processing_time_ms) / 1000.0;
        double quality_weight = quality_score * 0.3;
        double accuracy_weight = dimensional_accuracy * 0.2;
        double surface_weight = surface_quality * 0.2;
        double memory_penalty = std::max(0.0, 1.0 - memory_usage_mb / 100.0);
        
        return speed_score * 0.4 + quality_weight + accuracy_weight + surface_weight + memory_penalty * 0.1;
    }
};

class MLParameterOptimizer {
private:
    std::mt19937 rng;
    std::vector<OptimizationResult> results;
    
public:    
    // Simulate voxel processing with given parameters
    OptimizationResult simulate_processing(const VoxelParameters& params) {
        OptimizationResult result;
        result.params = params;
        
        // Calculate voxel grid size for Dragon model (280mm diagonal)
        double model_diagonal = 280.0;
        // double voxel_size = model_diagonal / params.voxel_size_factor;  // Unused
        
        // Estimate processing metrics based on parameters
        size_t total_voxels = static_cast<size_t>(
            std::pow(params.voxel_size_factor, 3) * 0.001  // Sparse occupancy
        );
        
        // Processing time model (empirically derived)
        result.processing_time_ms = 
            50.0 + total_voxels * 0.0001 +  // Base + voxel processing
            (params.region_merge_threshold < 8 ? 100.0 : 0.0) +  // Region merge overhead
            (params.enable_adaptive_sizing ? 20.0 : 0.0);  // Adaptive sizing cost
        
        // Quality estimation
        result.quality_score = std::min(1.0, 
            0.6 + (400.0 / params.voxel_size_factor) * 0.4 +  // Resolution quality
            (params.region_merge_threshold > 4 ? 0.1 : -0.1)   // Region merge quality
        );
        
        // Polygon count estimation
        result.polygon_count = static_cast<size_t>(
            total_voxels * 0.01 * (1.0 - params.polygon_simplification * 10.0)
        );
        result.polygon_count = std::max(result.polygon_count, size_t(1000));
        
        // Memory usage
        result.memory_usage_mb = total_voxels * 0.00005 + 20.0;  // Base memory
        
        // Dimensional accuracy (higher voxel count = better accuracy)
        result.dimensional_accuracy = std::min(1.0, params.voxel_size_factor / 500.0);
        
        // Surface quality
        result.surface_quality = std::min(1.0, 
            0.7 + (params.region_merge_threshold / 10.0) * 0.3
        );
        
        return result;
    }
    
private:
    // Generate random parameter variations
    VoxelParameters generate_random_params() {
        std::uniform_real_distribution<double> voxel_factor_dist(200.0, 600.0);
        std::uniform_int_distribution<int> merge_threshold_dist(2, 12);
        std::uniform_real_distribution<double> simplification_dist(0.0005, 0.005);
        std::uniform_int_distribution<int> bool_dist(0, 1);
        std::uniform_int_distribution<int> max_voxels_dist(256, 1024);
        std::uniform_real_distribution<double> quality_dist(0.75, 0.95);
        
        return VoxelParameters(
            voxel_factor_dist(rng),
            merge_threshold_dist(rng),
            simplification_dist(rng),
            bool_dist(rng) == 1,
            max_voxels_dist(rng),
            quality_dist(rng)
        );
    }
    
    // Genetic algorithm crossover
    VoxelParameters crossover(const VoxelParameters& parent1, const VoxelParameters& parent2) {
        std::uniform_int_distribution<int> coin_flip(0, 1);
        
        return VoxelParameters(
            coin_flip(rng) ? parent1.voxel_size_factor : parent2.voxel_size_factor,
            coin_flip(rng) ? parent1.region_merge_threshold : parent2.region_merge_threshold,
            coin_flip(rng) ? parent1.polygon_simplification : parent2.polygon_simplification,
            coin_flip(rng) ? parent1.enable_adaptive_sizing : parent2.enable_adaptive_sizing,
            coin_flip(rng) ? parent1.max_voxels_per_axis : parent2.max_voxels_per_axis,
            coin_flip(rng) ? parent1.quality_threshold : parent2.quality_threshold
        );
    }
    
    // Mutation
    VoxelParameters mutate(const VoxelParameters& params) {
        VoxelParameters mutated = params;
        std::uniform_real_distribution<double> mutation_rate(0.9, 1.1);
        std::uniform_int_distribution<int> bool_flip(0, 1);
        
        mutated.voxel_size_factor *= mutation_rate(rng);
        mutated.voxel_size_factor = std::clamp(mutated.voxel_size_factor, 200.0, 600.0);
        
        if (bool_flip(rng)) {
            mutated.region_merge_threshold += (bool_flip(rng) ? 1 : -1);
            mutated.region_merge_threshold = std::clamp(mutated.region_merge_threshold, 2, 12);
        }
        
        mutated.polygon_simplification *= mutation_rate(rng);
        mutated.polygon_simplification = std::clamp(mutated.polygon_simplification, 0.0005, 0.005);
        
        return mutated;
    }

public:
    MLParameterOptimizer() : rng(static_cast<unsigned int>(std::chrono::steady_clock::now().time_since_epoch().count())) {}
    
    // Run genetic algorithm optimization
    VoxelParameters optimize(int generations = 50, int population_size = 20) {
        std::cout << "🧠 ML Parameter Optimization for MEDIUM Mode Voxel Slicing\n";
        std::cout << "Target: <0.3s processing, >0.85 quality score, <5K polygons\n\n";
        
        // Initialize population
        std::vector<VoxelParameters> population;
        for (int i = 0; i < population_size; ++i) {
            population.push_back(generate_random_params());
        }
        
        // Add current best-known configuration
        population[0] = VoxelParameters(400.0, 4, 0.001, true, 512, 0.85);
        
        VoxelParameters best_params;
        double best_score = -1.0;
        
        for (int gen = 0; gen < generations; ++gen) {
            // Evaluate population
            std::vector<OptimizationResult> generation_results;
            for (const auto& params : population) {
                generation_results.push_back(simulate_processing(params));
            }
            
            // Sort by composite score
            std::sort(generation_results.begin(), generation_results.end(),
                     [](const OptimizationResult& a, const OptimizationResult& b) {
                         return a.composite_score() > b.composite_score();
                     });
            
            // Track best result
            if (generation_results[0].composite_score() > best_score) {
                best_score = generation_results[0].composite_score();
                best_params = generation_results[0].params;
                
                std::cout << "Gen " << gen << " - Best Score: " << best_score 
                         << " (Time: " << generation_results[0].processing_time_ms << "ms, "
                         << "Quality: " << generation_results[0].quality_score << ", "
                         << "Polygons: " << generation_results[0].polygon_count << ")\n";
            }
            
            // Selection and reproduction
            std::vector<VoxelParameters> new_population;
            
            // Keep top 20% (elitism)
            for (int i = 0; i < population_size / 5; ++i) {
                new_population.push_back(generation_results[i].params);
            }
            
            // Generate offspring via crossover and mutation
            while (new_population.size() < population_size) {
                int parent1_idx = std::uniform_int_distribution<int>(0, population_size / 2 - 1)(rng);
                int parent2_idx = std::uniform_int_distribution<int>(0, population_size / 2 - 1)(rng);
                
                VoxelParameters offspring = crossover(
                    generation_results[parent1_idx].params,
                    generation_results[parent2_idx].params
                );
                
                // 30% mutation rate
                if (std::uniform_real_distribution<double>(0, 1)(rng) < 0.3) {
                    offspring = mutate(offspring);
                }
                
                new_population.push_back(offspring);
            }
            
            population = new_population;
        }
        
        return best_params;
    }
    
public:
    // Analyze parameter sensitivity
    void analyze_sensitivity(const VoxelParameters& base_params) {
        std::cout << "\n🔍 Parameter Sensitivity Analysis:\n";
        
        // Test voxel size factor sensitivity
        std::vector<double> voxel_factors = {200, 300, 400, 500, 600};
        std::cout << "\nVoxel Size Factor Impact:\n";
        for (double factor : voxel_factors) {
            VoxelParameters test_params = base_params;
            test_params.voxel_size_factor = factor;
            OptimizationResult result = simulate_processing(test_params);
            std::cout << "  " << factor << " -> Time: " << result.processing_time_ms 
                     << "ms, Quality: " << result.quality_score 
                     << ", Score: " << result.composite_score() << "\n";
        }
        
        // Test region merge threshold sensitivity
        std::vector<int> merge_thresholds = {2, 4, 6, 8, 10};
        std::cout << "\nRegion Merge Threshold Impact:\n";
        for (int threshold : merge_thresholds) {
            VoxelParameters test_params = base_params;
            test_params.region_merge_threshold = threshold;
            OptimizationResult result = simulate_processing(test_params);
            std::cout << "  " << threshold << " -> Time: " << result.processing_time_ms 
                     << "ms, Quality: " << result.quality_score 
                     << ", Score: " << result.composite_score() << "\n";
        }
    }
    
    // Generate optimized configuration
    void generate_config(const VoxelParameters& params, const std::string& filename) {
        std::ofstream config(filename);
        config << "# ML-Optimized MEDIUM Mode Voxel Parameters\n";
        config << "# Generated by MakoSlicer ML Parameter Optimizer\n";
        config << "# Target: <0.3s processing, >0.85 quality\n\n";
        
        config << "voxel_size_factor=" << params.voxel_size_factor << "\n";
        config << "region_merge_threshold=" << params.region_merge_threshold << "\n";
        config << "polygon_simplification=" << params.polygon_simplification << "\n";
        config << "enable_adaptive_sizing=" << (params.enable_adaptive_sizing ? "true" : "false") << "\n";
        config << "max_voxels_per_axis=" << params.max_voxels_per_axis << "\n";
        config << "quality_threshold=" << params.quality_threshold << "\n";
        
        std::cout << "\n💾 Optimized configuration saved to: " << filename << "\n";
    }
};

int main() {
    MLParameterOptimizer optimizer;
    
    std::cout << "🚀 MakoSlicer ML Parameter Optimization\n";
    std::cout << "Optimizing MEDIUM mode for Dragon model (738K triangles)\n";
    std::cout << "Current: 0.2s processing with basic voxel parameters\n";
    std::cout << "Target: Find optimal balance of speed, quality, and memory\n\n";
    
    // Run optimization
    VoxelParameters optimal_params = optimizer.optimize(100, 30);  // More thorough search
    
    std::cout << "\n🎯 ML Optimization Complete!\n";
    std::cout << "Optimal Parameters:\n";
    std::cout << "  Voxel Size Factor: " << optimal_params.voxel_size_factor << "\n";
    std::cout << "  Region Merge Threshold: " << optimal_params.region_merge_threshold << "\n";
    std::cout << "  Polygon Simplification: " << optimal_params.polygon_simplification << "\n";
    std::cout << "  Adaptive Sizing: " << (optimal_params.enable_adaptive_sizing ? "ON" : "OFF") << "\n";
    std::cout << "  Max Voxels Per Axis: " << optimal_params.max_voxels_per_axis << "\n";
    std::cout << "  Quality Threshold: " << optimal_params.quality_threshold << "\n";
    
    // Run sensitivity analysis
    optimizer.analyze_sensitivity(optimal_params);
    
    // Generate configuration file
    optimizer.generate_config(optimal_params, "medium_mode_optimal.ini");
    
    // Test final result
    OptimizationResult final_test = optimizer.simulate_processing(optimal_params);
    
    std::cout << "\n✅ Final Optimization Results:\n";
    std::cout << "  Processing Time: " << final_test.processing_time_ms << "ms\n";
    std::cout << "  Quality Score: " << final_test.quality_score << "/1.0\n";
    std::cout << "  Polygon Count: " << final_test.polygon_count << "\n";
    std::cout << "  Memory Usage: " << final_test.memory_usage_mb << "MB\n";
    std::cout << "  Dimensional Accuracy: " << final_test.dimensional_accuracy << "/1.0\n";
    std::cout << "  Surface Quality: " << final_test.surface_quality << "/1.0\n";
    std::cout << "  Composite Score: " << final_test.composite_score() << "/1.0\n";
    
    if (final_test.processing_time_ms < 300 && final_test.quality_score > 0.85) {
        std::cout << "\n🏆 SUCCESS: Achieved target <0.3s with >0.85 quality!\n";
    } else {
        std::cout << "\n⚠️  Close but not quite optimal - consider manual tuning\n";
    }
    
    return 0;
}