#pragma once

/**
 * @file duplicate_model_optimizer.hpp
 * @brief Intelligent Duplicate Model Detection and Optimization
 * 
 * Advanced system for detecting duplicate models and optimizing slicing:
 * - Geometric hash comparison for fast duplicate detection
 * - Smart slicing options: identical slicing vs per-part optimization  
 * - Batch processing for identical models
 * - Memory and processing time optimization
 * - Test-specific duplicate handling for quality validation
 */

#include "../geometry/geometry_types.hpp"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <unordered_map>
#include <unordered_set>

namespace mako::optimization {

// Model identification and comparison
struct ModelFingerprint {
    std::string geometric_hash;        // Hash of vertices and faces
    std::string volume_hash;           // Hash based on volume and surface area
    double total_volume = 0.0;         // Total model volume in mm³
    double surface_area = 0.0;         // Surface area in mm²
    mako::geometry::BoundingBox bbox;  // Bounding box dimensions
    int vertex_count = 0;              // Number of vertices
    int triangle_count = 0;            // Number of triangles
    
    // Geometric statistics for fuzzy matching
    double aspect_ratio_xy = 1.0;      // X/Y dimension ratio
    double aspect_ratio_xz = 1.0;      // X/Z dimension ratio  
    double aspect_ratio_yz = 1.0;      // Y/Z dimension ratio
    double compactness = 0.0;          // Volume/surface_area ratio
    
    // Transform information
    mako::geometry::Point3D position;  // Model position
    mako::geometry::Point3D rotation;  // Model rotation (euler angles)
    mako::geometry::Point3D scale;     // Model scaling factors
    
    bool is_valid = false;
    std::string model_path;            // Original file path
    std::string model_name;            // Display name
};

// Duplicate detection results
struct DuplicateGroup {
    std::string group_id;              // Unique group identifier
    ModelFingerprint master_model;     // Representative model for the group
    std::vector<std::string> model_ids; // All models in this group
    std::vector<mako::geometry::Point3D> positions; // Positions of duplicates
    
    // Grouping statistics
    int duplicate_count = 0;           // Number of duplicates
    bool exact_match = true;           // True if geometrically identical
    bool transform_match = false;      // True if identical after transformation
    double similarity_score = 1.0;    // 0.0-1.0 similarity metric
    
    // Processing recommendations
    std::string recommended_strategy;  // "identical", "per_part", "batch"
    double estimated_time_savings = 0.0; // Seconds saved by optimization
    double estimated_memory_savings = 0.0; // MB saved by optimization
};

// Slicing optimization strategies
enum class DuplicateStrategy {
    IDENTICAL_SLICING,     // Slice once, copy result to all instances
    PER_PART_SLICING,      // Slice each part individually (for testing)
    BATCH_OPTIMIZATION,    // Optimize slicing parameters across all parts
    SELECTIVE_REUSE        // Reuse compatible slicing between similar parts
};

// Optimization configuration
struct DuplicateOptimizationConfig {
    // Detection sensitivity
    double geometric_tolerance = 0.001;    // Geometric matching tolerance (mm)
    double volume_tolerance = 0.01;        // Volume matching tolerance (1%)
    bool allow_transform_matching = true;  // Match scaled/rotated duplicates
    bool allow_fuzzy_matching = true;      // Match similar (not identical) models
    double fuzzy_similarity_threshold = 0.95; // Minimum similarity for fuzzy matching
    
    // Processing preferences
    DuplicateStrategy default_strategy = DuplicateStrategy::IDENTICAL_SLICING;
    bool auto_apply_optimization = false;  // Apply optimization without user confirmation
    bool preserve_individual_positions = true; // Maintain original model positions
    
    // Memory management
    bool enable_memory_pooling = true;     // Pool memory for identical models
    bool enable_result_caching = true;     // Cache slicing results for reuse
    int max_cache_size_mb = 1024;          // Maximum cache size in MB
    
    // Quality control
    bool enable_test_mode_detection = true; // Detect test scenarios automatically
    std::string test_mode_strategy = "per_part"; // Strategy for test prints
};

// Processing results and statistics
struct OptimizationResults {
    int total_models = 0;
    int unique_models = 0;
    int duplicate_groups = 0;
    int total_duplicates = 0;
    
    // Performance metrics
    double processing_time_original = 0.0;  // Estimated time without optimization
    double processing_time_optimized = 0.0; // Actual time with optimization
    double time_savings = 0.0;              // Time saved in seconds
    double memory_usage_mb = 0.0;           // Peak memory usage
    double memory_savings_mb = 0.0;         // Memory saved by optimization
    
    // Quality metrics
    std::vector<std::string> warnings;      // Processing warnings
    std::vector<std::string> recommendations; // User recommendations
    bool optimization_successful = true;
    std::string error_message;
    
    // Detailed breakdown
    std::map<std::string, DuplicateGroup> duplicate_groups;
    std::map<DuplicateStrategy, int> strategy_usage; // How many times each strategy was used
};

// Main duplicate model optimizer
class DuplicateModelOptimizer {
public:
    DuplicateModelOptimizer();
    ~DuplicateModelOptimizer() = default;
    
    // Configuration
    void set_optimization_config(const DuplicateOptimizationConfig& config);
    DuplicateOptimizationConfig get_optimization_config() const;
    
    // Model analysis
    ModelFingerprint generate_model_fingerprint(const mako::geometry::Mesh& model, 
                                               const std::string& model_path = "");
    
    std::vector<DuplicateGroup> detect_duplicates(
        const std::vector<std::pair<std::string, mako::geometry::Mesh>>& models);
    
    bool are_models_identical(const ModelFingerprint& model1, const ModelFingerprint& model2);
    double calculate_model_similarity(const ModelFingerprint& model1, const ModelFingerprint& model2);
    
    // Optimization strategies
    OptimizationResults optimize_duplicate_processing(
        const std::vector<std::pair<std::string, mako::geometry::Mesh>>& models);
    
    DuplicateStrategy recommend_strategy(const DuplicateGroup& group);
    std::string get_strategy_description(DuplicateStrategy strategy);
    
    // Batch processing
    struct BatchProcessingPlan {
        std::vector<DuplicateGroup> groups;
        std::map<std::string, DuplicateStrategy> group_strategies;
        double estimated_time_savings = 0.0;
        std::vector<std::string> processing_order; // Optimal processing order
    };
    
    BatchProcessingPlan create_batch_processing_plan(
        const std::vector<DuplicateGroup>& duplicate_groups);
    
    // Test mode detection
    struct TestScenario {
        bool is_test_scenario = false;
        std::string test_type;              // "parameter_test", "quality_test", "material_test"
        std::vector<std::string> test_variations; // What varies between duplicates
        std::string recommended_approach;   // Specific recommendation for this test
    };
    
    TestScenario detect_test_scenario(const std::vector<DuplicateGroup>& duplicate_groups);
    
    // Memory management
    void clear_cache();
    size_t get_cache_size_bytes();
    std::map<std::string, size_t> get_cache_statistics();
    
    // User interaction
    struct UserChoicePrompt {
        std::string group_id;
        std::string message;                // User-friendly description
        std::vector<std::string> options;   // Available choices
        std::string recommended_option;     // Recommended choice
        std::string reasoning;              // Why this option is recommended
    };
    
    std::vector<UserChoicePrompt> generate_user_prompts(
        const std::vector<DuplicateGroup>& duplicate_groups);
    
    bool apply_user_choices(const std::map<std::string, DuplicateStrategy>& user_choices);
    
    // Advanced features
    bool enable_learning_mode(bool enabled); // Learn from user preferences
    std::map<std::string, DuplicateStrategy> get_learned_preferences();
    
    // Export/Import optimization data
    bool export_optimization_data(const std::string& file_path, 
                                 const OptimizationResults& results);
    OptimizationResults import_optimization_data(const std::string& file_path);
    
private:
    DuplicateOptimizationConfig config_;
    std::unordered_map<std::string, ModelFingerprint> fingerprint_cache_;
    std::unordered_map<std::string, std::vector<uint8_t>> slicing_result_cache_;
    std::map<std::string, DuplicateStrategy> learned_preferences_;
    
    // Internal processing methods
    std::string calculate_geometric_hash(const mako::geometry::Mesh& model);
    std::string calculate_volume_hash(const mako::geometry::Mesh& model);
    mako::geometry::BoundingBox calculate_bounding_box(const mako::geometry::Mesh& model);
    
    double calculate_volume(const mako::geometry::Mesh& model);
    double calculate_surface_area(const mako::geometry::Mesh& model);
    double calculate_compactness(double volume, double surface_area);
    
    // Grouping algorithms
    std::vector<DuplicateGroup> group_by_exact_match(
        const std::vector<std::pair<std::string, ModelFingerprint>>& fingerprints);
    
    std::vector<DuplicateGroup> group_by_similarity(
        const std::vector<std::pair<std::string, ModelFingerprint>>& fingerprints,
        double similarity_threshold);
    
    // Strategy optimization
    double estimate_processing_time(const DuplicateGroup& group, DuplicateStrategy strategy);
    double estimate_memory_usage(const DuplicateGroup& group, DuplicateStrategy strategy);
    
    // Cache management
    void update_fingerprint_cache(const std::string& model_id, const ModelFingerprint& fingerprint);
    void cleanup_old_cache_entries();
    
    // Learning system
    void record_user_choice(const std::string& group_signature, DuplicateStrategy chosen_strategy);
    DuplicateStrategy predict_user_preference(const DuplicateGroup& group);
    
    // Utility methods
    std::string generate_group_id();
    std::string generate_group_signature(const DuplicateGroup& group);
    bool is_likely_test_scenario(const std::vector<DuplicateGroup>& groups);
};

// Utility functions
namespace duplicate_optimizer_utils {
    
    // Hash and comparison utilities
    std::string hash_mesh_geometry(const mako::geometry::Mesh& mesh);
    std::string hash_double_array(const std::vector<double>& values, double tolerance = 1e-6);
    bool compare_with_tolerance(double a, double b, double tolerance);
    
    // Model analysis
    std::vector<double> extract_geometric_features(const mako::geometry::Mesh& mesh);
    bool is_model_axis_aligned(const mako::geometry::Mesh& mesh);
    mako::geometry::Point3D calculate_centroid(const mako::geometry::Mesh& mesh);
    
    // Performance estimation
    double estimate_slicing_time(const ModelFingerprint& model);
    double estimate_memory_requirement(const ModelFingerprint& model);
    
    // Test scenario analysis  
    bool models_differ_only_in_position(const std::vector<ModelFingerprint>& models);
    bool models_differ_only_in_scale(const std::vector<ModelFingerprint>& models);
    std::vector<std::string> identify_differences(const ModelFingerprint& model1, 
                                                 const ModelFingerprint& model2);
    
    // Optimization recommendations
    std::string format_time_savings(double seconds);
    std::string format_memory_savings(double megabytes);
    std::string generate_optimization_summary(const OptimizationResults& results);
}

} // namespace mako::optimization