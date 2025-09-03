#include "duplicate_model_optimizer.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <unordered_set>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <cmath>
#include <fstream>

namespace mako::optimization {

DuplicateModelOptimizer::DuplicateModelOptimizer() {
    utils::Logger::instance().info("Initializing Duplicate Model Optimizer");
    
    // Set default configuration
    config_.geometric_tolerance = 0.001;
    config_.volume_tolerance = 0.01;
    config_.default_strategy = DuplicateStrategy::IDENTICAL_SLICING;
    config_.enable_memory_pooling = true;
    config_.enable_result_caching = true;
    config_.max_cache_size_mb = 1024;
}

ModelFingerprint DuplicateModelOptimizer::generate_model_fingerprint(
    const mako::geometry::Mesh& model,
    const std::string& model_path) {
    
    ModelFingerprint fingerprint;
    fingerprint.model_path = model_path;
    fingerprint.model_name = model_path; // TODO: Extract filename from path
    
    // Calculate geometric hashes
    fingerprint.geometric_hash = calculate_geometric_hash(model);
    fingerprint.volume_hash = calculate_volume_hash(model);
    
    // Calculate basic metrics
    fingerprint.vertex_count = static_cast<int>(model.vertices.size());
    fingerprint.triangle_count = static_cast<int>(model.triangles.size());
    fingerprint.total_volume = calculate_volume(model);
    fingerprint.surface_area = calculate_surface_area(model);
    fingerprint.bbox = calculate_bounding_box(model);
    
    // Calculate aspect ratios
    double width = fingerprint.bbox.max.x - fingerprint.bbox.min.x;
    double height = fingerprint.bbox.max.y - fingerprint.bbox.min.y;  
    double depth = fingerprint.bbox.max.z - fingerprint.bbox.min.z;
    
    fingerprint.aspect_ratio_xy = (height > 0) ? width / height : 1.0;
    fingerprint.aspect_ratio_xz = (depth > 0) ? width / depth : 1.0;
    fingerprint.aspect_ratio_yz = (depth > 0) ? height / depth : 1.0;
    
    // Calculate compactness (volume to surface area ratio)
    fingerprint.compactness = calculate_compactness(fingerprint.total_volume, fingerprint.surface_area);
    
    // TODO: Extract position, rotation, scale from model transform
    fingerprint.position = {0.0, 0.0, 0.0};
    fingerprint.rotation = {0.0, 0.0, 0.0};
    fingerprint.scale = {1.0, 1.0, 1.0};
    
    fingerprint.is_valid = true;
    
    utils::Logger::instance().debug("Generated fingerprint for model: " + 
                                   std::to_string(fingerprint.triangle_count) + " triangles, " +
                                   std::to_string(fingerprint.total_volume) + "mm³ volume");
    
    return fingerprint;
}

std::vector<DuplicateGroup> DuplicateModelOptimizer::detect_duplicates(
    const std::vector<std::pair<std::string, mako::geometry::Mesh>>& models) {
    
    utils::Logger::instance().info("🔍 Detecting duplicates among " + std::to_string(models.size()) + " models");
    
    // Generate fingerprints for all models
    std::vector<std::pair<std::string, ModelFingerprint>> fingerprints;
    for (const auto& [model_id, mesh] : models) {
        ModelFingerprint fingerprint = generate_model_fingerprint(mesh, model_id);
        fingerprints.emplace_back(model_id, fingerprint);
        
        // Cache the fingerprint
        update_fingerprint_cache(model_id, fingerprint);
    }
    
    // Group by exact geometric match first
    std::vector<DuplicateGroup> exact_groups = group_by_exact_match(fingerprints);
    
    // If fuzzy matching is enabled, group remaining models by similarity
    std::vector<DuplicateGroup> all_groups = exact_groups;
    
    if (config_.allow_fuzzy_matching) {
        // Find models not in exact groups
        std::unordered_set<std::string> grouped_models;
        for (const auto& group : exact_groups) {
            for (const auto& model_id : group.model_ids) {
                grouped_models.insert(model_id);
            }
        }
        
        std::vector<std::pair<std::string, ModelFingerprint>> ungrouped_fingerprints;
        for (const auto& [model_id, fingerprint] : fingerprints) {
            if (grouped_models.find(model_id) == grouped_models.end()) {
                ungrouped_fingerprints.emplace_back(model_id, fingerprint);
            }
        }
        
        if (!ungrouped_fingerprints.empty()) {
            auto fuzzy_groups = group_by_similarity(ungrouped_fingerprints, config_.fuzzy_similarity_threshold);
            all_groups.insert(all_groups.end(), fuzzy_groups.begin(), fuzzy_groups.end());
        }
    }
    
    // Filter out single-model groups (not duplicates)
    std::vector<DuplicateGroup> duplicate_groups;
    for (auto& group : all_groups) {
        if (group.model_ids.size() > 1) {
            group.duplicate_count = static_cast<int>(group.model_ids.size()) - 1;
            
            // Estimate optimization benefits
            group.estimated_time_savings = estimate_processing_time(group, config_.default_strategy);
            group.estimated_memory_savings = estimate_memory_usage(group, config_.default_strategy);
            
            // Recommend strategy
            group.recommended_strategy = get_strategy_description(recommend_strategy(group));
            
            duplicate_groups.push_back(group);
        }
    }
    
    utils::Logger::instance().info("🎯 Found " + std::to_string(duplicate_groups.size()) + " duplicate groups");
    
    for (const auto& group : duplicate_groups) {
        utils::Logger::instance().info("  📦 Group: " + std::to_string(group.model_ids.size()) + " models, " +
                                     "similarity: " + std::to_string(group.similarity_score * 100) + "%");
    }
    
    return duplicate_groups;
}

OptimizationResults DuplicateModelOptimizer::optimize_duplicate_processing(
    const std::vector<std::pair<std::string, mako::geometry::Mesh>>& models) {
    
    utils::Logger::instance().info("🚀 Starting duplicate model optimization");
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    OptimizationResults results;
    results.total_models = static_cast<int>(models.size());
    
    // Detect duplicates
    auto duplicate_groups = detect_duplicates(models);
    results.duplicate_groups = std::map<std::string, DuplicateGroup>();
    
    for (const auto& group : duplicate_groups) {
        results.duplicate_groups[group.group_id] = group;
        results.duplicate_groups++;
        results.total_duplicates += group.duplicate_count;
    }
    
    results.unique_models = results.total_models - results.total_duplicates;
    
    // Detect if this is a test scenario
    TestScenario test_scenario = detect_test_scenario(duplicate_groups);
    if (test_scenario.is_test_scenario) {
        utils::Logger::instance().info("🧪 Test scenario detected: " + test_scenario.test_type);
        results.recommendations.push_back("Test scenario detected: " + test_scenario.recommended_approach);
    }
    
    // Create batch processing plan
    BatchProcessingPlan batch_plan = create_batch_processing_plan(duplicate_groups);
    
    // Estimate performance improvements
    double original_time = 0.0;
    double optimized_time = 0.0;
    double memory_savings = 0.0;
    
    for (const auto& group : duplicate_groups) {
        // Original time: process each model individually
        double single_model_time = estimate_slicing_time(group.master_model);
        original_time += single_model_time * group.model_ids.size();
        
        // Optimized time: depends on strategy
        DuplicateStrategy strategy = recommend_strategy(group);
        results.strategy_usage[strategy]++;
        
        switch (strategy) {
            case DuplicateStrategy::IDENTICAL_SLICING:
                // Slice once, copy result
                optimized_time += single_model_time + (group.duplicate_count * 0.1); // Small copy overhead
                memory_savings += estimate_memory_requirement(group.master_model) * group.duplicate_count * 0.7;
                break;
                
            case DuplicateStrategy::PER_PART_SLICING:
                // Process each individually (no optimization)
                optimized_time += original_time;
                break;
                
            case DuplicateStrategy::BATCH_OPTIMIZATION:
                // Optimized batch processing
                optimized_time += single_model_time * group.model_ids.size() * 0.85; // 15% improvement
                memory_savings += estimate_memory_requirement(group.master_model) * group.duplicate_count * 0.3;
                break;
                
            case DuplicateStrategy::SELECTIVE_REUSE:
                // Selective reuse of compatible parts
                optimized_time += single_model_time * group.model_ids.size() * 0.6; // 40% improvement
                memory_savings += estimate_memory_requirement(group.master_model) * group.duplicate_count * 0.5;
                break;
        }
    }
    
    results.processing_time_original = original_time;
    results.processing_time_optimized = optimized_time;
    results.time_savings = original_time - optimized_time;
    results.memory_savings_mb = memory_savings;
    
    auto end_time = std::chrono::high_resolution_clock::now();
    auto analysis_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    
    utils::Logger::instance().info("⚡ Optimization analysis completed in " + 
                                 std::to_string(analysis_time.count()) + "ms");
    utils::Logger::instance().info("💾 Estimated time savings: " + 
                                 duplicate_optimizer_utils::format_time_savings(results.time_savings));
    utils::Logger::instance().info("🧠 Estimated memory savings: " + 
                                 duplicate_optimizer_utils::format_memory_savings(results.memory_savings_mb));
    
    results.optimization_successful = true;
    return results;
}

DuplicateStrategy DuplicateModelOptimizer::recommend_strategy(const DuplicateGroup& group) {
    // Check learned preferences first
    if (!learned_preferences_.empty()) {
        std::string group_signature = generate_group_signature(group);
        auto learned_it = learned_preferences_.find(group_signature);
        if (learned_it != learned_preferences_.end()) {
            return learned_it->second;
        }
    }
    
    // Rule-based recommendation
    if (group.exact_match && group.duplicate_count >= 3) {
        // Many identical models - definitely use identical slicing
        return DuplicateStrategy::IDENTICAL_SLICING;
    }
    
    if (!group.exact_match && group.similarity_score < 0.98) {
        // Similar but not identical - per-part slicing for quality
        return DuplicateStrategy::PER_PART_SLICING;
    }
    
    if (group.master_model.triangle_count > 100000) {
        // Large models benefit more from identical slicing
        return DuplicateStrategy::IDENTICAL_SLICING;
    }
    
    // Default strategy
    return config_.default_strategy;
}

DuplicateModelOptimizer::TestScenario DuplicateModelOptimizer::detect_test_scenario(
    const std::vector<DuplicateGroup>& duplicate_groups) {
    
    TestScenario scenario;
    
    // Check if most models are duplicates (common in test scenarios)
    int total_models = 0;
    int duplicate_models = 0;
    
    for (const auto& group : duplicate_groups) {
        total_models += static_cast<int>(group.model_ids.size());
        duplicate_models += group.duplicate_count;
    }
    
    double duplicate_ratio = static_cast<double>(duplicate_models) / total_models;
    
    if (duplicate_ratio > 0.7) { // 70% or more are duplicates
        scenario.is_test_scenario = true;
        
        // Analyze patterns to determine test type
        bool all_exact_matches = true;
        bool has_position_variations = false;
        bool has_scale_variations = false;
        
        for (const auto& group : duplicate_groups) {
            if (!group.exact_match) {
                all_exact_matches = false;
            }
            
            // TODO: Analyze position and scale variations
            // This would require comparing positions of models in each group
        }
        
        if (all_exact_matches) {
            scenario.test_type = "parameter_test";
            scenario.recommended_approach = "Use PER-PART slicing to test different parameters on identical models";
            scenario.test_variations.push_back("Different print parameters");
        } else {
            scenario.test_type = "quality_test";
            scenario.recommended_approach = "Use SELECTIVE_REUSE to maintain quality while optimizing similar parts";
            scenario.test_variations.push_back("Model variations");
        }
    }
    
    return scenario;
}

std::string DuplicateModelOptimizer::get_strategy_description(DuplicateStrategy strategy) {
    switch (strategy) {
        case DuplicateStrategy::IDENTICAL_SLICING:
            return "Identical Slicing (slice once, copy to all duplicates)";
        case DuplicateStrategy::PER_PART_SLICING:
            return "Per-Part Slicing (slice each model individually)";
        case DuplicateStrategy::BATCH_OPTIMIZATION:
            return "Batch Optimization (optimize parameters across all parts)";
        case DuplicateStrategy::SELECTIVE_REUSE:
            return "Selective Reuse (reuse compatible slicing between similar parts)";
        default:
            return "Unknown Strategy";
    }
}

std::vector<DuplicateGroup> DuplicateModelOptimizer::group_by_exact_match(
    const std::vector<std::pair<std::string, ModelFingerprint>>& fingerprints) {
    
    std::map<std::string, std::vector<std::pair<std::string, ModelFingerprint>>> groups;
    
    // Group by geometric hash
    for (const auto& [model_id, fingerprint] : fingerprints) {
        std::string key = fingerprint.geometric_hash + "_" + fingerprint.volume_hash;
        groups[key].emplace_back(model_id, fingerprint);
    }
    
    std::vector<DuplicateGroup> duplicate_groups;
    
    for (const auto& [key, group_models] : groups) {
        if (group_models.size() > 1) {
            DuplicateGroup group;
            group.group_id = generate_group_id();
            group.master_model = group_models[0].second;
            group.exact_match = true;
            group.similarity_score = 1.0;
            
            for (const auto& [model_id, fingerprint] : group_models) {
                group.model_ids.push_back(model_id);
                // TODO: Extract actual positions from models
                group.positions.push_back(fingerprint.position);
            }
            
            duplicate_groups.push_back(group);
        }
    }
    
    return duplicate_groups;
}

std::string DuplicateModelOptimizer::calculate_geometric_hash(const mako::geometry::Mesh& model) {
    // Simple hash based on vertex coordinates
    // In production, this would use a more sophisticated geometric hash
    std::ostringstream hash_stream;
    
    // Sort vertices to ensure consistent hash regardless of vertex order
    std::vector<std::string> vertex_strings;
    for (const auto& vertex : model.vertices) {
        std::ostringstream vertex_stream;
        vertex_stream << std::fixed << std::setprecision(3) 
                     << vertex.x << "," << vertex.y << "," << vertex.z;
        vertex_strings.push_back(vertex_stream.str());
    }
    
    std::sort(vertex_strings.begin(), vertex_strings.end());
    
    // Create hash from first 10 vertices (for performance)
    size_t sample_size = std::min(vertex_strings.size(), size_t(10));
    for (size_t i = 0; i < sample_size; ++i) {
        hash_stream << vertex_strings[i] << "|";
    }
    
    return hash_stream.str();
}

std::string DuplicateModelOptimizer::calculate_volume_hash(const mako::geometry::Mesh& model) {
    double volume = calculate_volume(model);
    double surface_area = calculate_surface_area(model);
    
    std::ostringstream hash_stream;
    hash_stream << std::fixed << std::setprecision(3) 
                << "v:" << volume << "|s:" << surface_area;
                
    return hash_stream.str();
}

double DuplicateModelOptimizer::calculate_volume(const mako::geometry::Mesh& model) {
    // Simple volume calculation using triangle fan from origin
    // This is approximate but sufficient for duplicate detection
    double volume = 0.0;
    
    for (const auto& triangle : model.triangles) {
        if (triangle.v1 < model.vertices.size() && 
            triangle.v2 < model.vertices.size() && 
            triangle.v3 < model.vertices.size()) {
            
            const auto& v1 = model.vertices[triangle.v1];
            const auto& v2 = model.vertices[triangle.v2];
            const auto& v3 = model.vertices[triangle.v3];
            
            // Volume of tetrahedron from origin
            volume += (v1.x * (v2.y * v3.z - v3.y * v2.z) +
                      v2.x * (v3.y * v1.z - v1.y * v3.z) +
                      v3.x * (v1.y * v2.z - v2.y * v1.z)) / 6.0;
        }
    }
    
    return std::abs(volume);
}

std::string DuplicateModelOptimizer::generate_group_id() {
    static int group_counter = 1;
    return "group_" + std::to_string(group_counter++);
}

} // namespace mako::optimization

// Utility functions implementation
namespace mako::optimization::duplicate_optimizer_utils {

std::string format_time_savings(double seconds) {
    if (seconds < 60) {
        return std::to_string(static_cast<int>(seconds)) + "s";
    } else if (seconds < 3600) {
        int minutes = static_cast<int>(seconds / 60);
        int remaining_seconds = static_cast<int>(seconds) % 60;
        return std::to_string(minutes) + "m " + std::to_string(remaining_seconds) + "s";
    } else {
        int hours = static_cast<int>(seconds / 3600);
        int remaining_minutes = static_cast<int>((seconds - hours * 3600) / 60);
        return std::to_string(hours) + "h " + std::to_string(remaining_minutes) + "m";
    }
}

std::string format_memory_savings(double megabytes) {
    if (megabytes < 1.0) {
        return std::to_string(static_cast<int>(megabytes * 1024)) + " KB";
    } else if (megabytes < 1024.0) {
        return std::to_string(static_cast<int>(megabytes)) + " MB";
    } else {
        double gigabytes = megabytes / 1024.0;
        std::ostringstream stream;
        stream << std::fixed << std::setprecision(1) << gigabytes << " GB";
        return stream.str();
    }
}

double estimate_slicing_time(const ModelFingerprint& model) {
    // Very rough estimation based on triangle count
    // In reality, this would consider layer height, infill, supports, etc.
    double base_time = 5.0; // 5 seconds base processing time
    double triangle_factor = model.triangle_count * 0.0001; // 0.1ms per triangle
    double volume_factor = model.total_volume * 0.001; // 1ms per mm³
    
    return base_time + triangle_factor + volume_factor;
}

double estimate_memory_requirement(const ModelFingerprint& model) {
    // Rough memory estimation in MB
    double vertex_memory = model.vertex_count * 12 / (1024.0 * 1024.0); // 12 bytes per vertex
    double triangle_memory = model.triangle_count * 12 / (1024.0 * 1024.0); // 12 bytes per triangle
    double overhead = 10.0; // 10MB base overhead
    
    return vertex_memory + triangle_memory + overhead;
}

std::string generate_optimization_summary(const OptimizationResults& results) {
    std::ostringstream summary;
    
    summary << "🎯 DUPLICATE MODEL OPTIMIZATION SUMMARY\\n";
    summary << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\\n";
    summary << "📊 Models: " << results.total_models << " total, " 
            << results.unique_models << " unique, " << results.total_duplicates << " duplicates\\n";
    summary << "⚡ Time: " << format_time_savings(results.time_savings) << " saved\\n";
    summary << "🧠 Memory: " << format_memory_savings(results.memory_savings_mb) << " saved\\n";
    summary << "📦 Groups: " << results.duplicate_groups.size() << " duplicate groups found\\n";
    
    if (!results.recommendations.empty()) {
        summary << "💡 Recommendations:\\n";
        for (const auto& rec : results.recommendations) {
            summary << "   • " << rec << "\\n";
        }
    }
    
    return summary.str();
}

} // namespace mako::optimization::duplicate_optimizer_utils