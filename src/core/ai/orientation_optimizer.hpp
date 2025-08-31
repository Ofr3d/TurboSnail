#pragma once

/**
 * @file orientation_optimizer.hpp
 * @brief AI-powered orientation optimization for 3D printing
 * 
 * Uses trained neural networks to intelligently determine optimal print orientation
 * that balances print time, support material usage, surface quality, and reliability.
 * 
 * Models trained on datasets like:
 * - Slice-100K (100,000 3D models with expert orientation labels)
 * - PrintNet (real print success/failure data)
 * - Custom datasets with print quality metrics
 */

#include "../geometry/geometry_types.hpp"
#include "../../utils/logging.hpp"
#include <vector>
#include <memory>
#include <string>

#ifdef MAKO_HAS_ONNX
#include <onnxruntime_cxx_api.h>
#endif

namespace mako::ai {

/**
 * @brief Orientation optimization result
 */
struct OrientationResult {
    bool success = false;
    std::string error_message;
    
    // Recommended orientation (rotation matrix)
    geometry::Matrix3x3 optimal_rotation;
    
    // Quality metrics for this orientation
    double print_time_score = 0.0;        // 0-1, higher = faster print
    double support_score = 0.0;           // 0-1, higher = less support needed  
    double surface_quality_score = 0.0;   // 0-1, higher = better visible surfaces
    double success_probability = 0.0;     // 0-1, likelihood of successful print
    
    // Detailed analysis
    double estimated_print_time_hours = 0.0;
    double support_volume_mm3 = 0.0;
    double overhang_area_mm2 = 0.0;
    int critical_overhangs = 0;
    
    // Alternative orientations
    std::vector<geometry::Matrix3x3> alternative_orientations;
    std::vector<double> alternative_scores;
    
    // Confidence and reasoning
    double confidence = 0.0;              // 0-1, model confidence
    std::vector<std::string> reasoning;   // Human-readable explanations
};

/**
 * @brief Optimization configuration
 */
struct OptimizationConfig {
    // Optimization priorities (0-1, must sum to 1.0)
    double speed_priority = 0.3;          // Minimize print time
    double material_priority = 0.3;       // Minimize support material
    double quality_priority = 0.3;        // Maximize surface quality
    double reliability_priority = 0.1;    // Maximize print success chance
    
    // Printer constraints
    geometry::BoundingBox build_volume;
    double max_overhang_angle = 45.0;     // degrees
    bool supports_enabled = true;
    
    // Quality requirements
    std::vector<std::string> visible_faces = {"front", "top"}; // Faces that need best quality
    double min_surface_quality = 0.7;     // 0-1 threshold
    double max_support_volume_ratio = 0.15; // % of model volume
    
    // Performance options
    int candidate_count = 16;             // Number of orientations to evaluate
    bool use_advanced_analysis = true;    // Enable detailed geometric analysis
    bool enable_gpu_acceleration = true;  // Use GPU if available
    
    // Model selection
    std::string model_path = "models/orientation_optimizer_v2.onnx";
    bool use_ensemble = false;            // Use multiple models for better accuracy
};

/**
 * @brief AI-powered orientation optimizer
 * 
 * This class uses trained neural networks to determine the optimal orientation
 * for 3D printing any given model. It considers geometric features, material
 * properties, printer constraints, and learned patterns from thousands of 
 * successful prints.
 * 
 * Usage:
 * ```cpp
 * OrientationOptimizer optimizer;
 * OptimizationConfig config;
 * config.speed_priority = 0.5;  // Prioritize speed
 * config.quality_priority = 0.3;
 * config.material_priority = 0.2;
 * 
 * auto result = optimizer.optimize_orientation(mesh, config);
 * if (result.success) {
 *     mesh.apply_rotation(result.optimal_rotation);
 * }
 * ```
 */
class OrientationOptimizer {
public:
    /**
     * @brief Constructor
     */
    OrientationOptimizer();
    
    /**
     * @brief Destructor
     */
    ~OrientationOptimizer();
    
    // ========================================================================
    // MAIN OPTIMIZATION API
    // ========================================================================
    
    /**
     * @brief Find optimal orientation for 3D printing
     * 
     * @param mesh Input 3D model
     * @param config Optimization parameters
     * @return Orientation recommendation with detailed analysis
     */
    OrientationResult optimize_orientation(const geometry::Mesh& mesh,
                                         const OptimizationConfig& config = {});
    
    /**
     * @brief Evaluate multiple orientations and rank them
     * 
     * @param mesh Input mesh
     * @param orientations List of orientations to evaluate
     * @param config Evaluation parameters
     * @return Ranked results for all orientations
     */
    std::vector<OrientationResult> evaluate_orientations(const geometry::Mesh& mesh,
                                                        const std::vector<geometry::Matrix3x3>& orientations,
                                                        const OptimizationConfig& config = {});
    
    /**
     * @brief Quick orientation assessment (fast, less accurate)
     * 
     * @param mesh Input mesh
     * @param orientation Orientation to assess
     * @return Basic quality scores
     */
    OrientationResult quick_assessment(const geometry::Mesh& mesh,
                                     const geometry::Matrix3x3& orientation);
    
    // ========================================================================
    // MODEL MANAGEMENT
    // ========================================================================
    
    /**
     * @brief Load AI model from file
     * 
     * @param model_path Path to ONNX model file
     * @return Success status
     */
    bool load_model(const std::string& model_path);
    
    /**
     * @brief Check if AI inference is available
     */
    bool is_ai_available() const;
    
    /**
     * @brief Get model information and capabilities
     */
    std::string get_model_info() const;
    
    // ========================================================================
    // CONFIGURATION
    // ========================================================================
    
    /**
     * @brief Enable/disable GPU acceleration
     */
    void set_gpu_acceleration(bool enable);
    
    /**
     * @brief Set thread count for CPU inference
     */
    void set_thread_count(int threads);
    
    /**
     * @brief Enable detailed logging for debugging
     */
    void set_verbose_logging(bool enable);

private:
    // ========================================================================
    // INTERNAL IMPLEMENTATION
    // ========================================================================
    
    class Impl; // PIMPL pattern for ONNX complexity
    std::unique_ptr<Impl> impl_;
    
    utils::Logger& logger_;
    
    // Feature extraction
    std::vector<float> extract_geometric_features(const geometry::Mesh& mesh,
                                                 const geometry::Matrix3x3& orientation);
    
    std::vector<float> extract_printability_features(const geometry::Mesh& mesh,
                                                    const geometry::Matrix3x3& orientation,
                                                    const OptimizationConfig& config);
    
    // Orientation generation
    std::vector<geometry::Matrix3x3> generate_candidate_orientations(const geometry::Mesh& mesh,
                                                                    int candidate_count);
    
    std::vector<geometry::Matrix3x3> generate_smart_orientations(const geometry::Mesh& mesh,
                                                               const OptimizationConfig& config);
    
    // Analysis functions
    double calculate_support_volume(const geometry::Mesh& mesh,
                                  const geometry::Matrix3x3& orientation,
                                  double overhang_angle);
    
    double calculate_surface_quality_score(const geometry::Mesh& mesh,
                                          const geometry::Matrix3x3& orientation,
                                          const std::vector<std::string>& visible_faces);
    
    double estimate_print_time(const geometry::Mesh& mesh,
                              const geometry::Matrix3x3& orientation,
                              const OptimizationConfig& config);
    
    // Fallback implementations (when ONNX not available)
    OrientationResult fallback_optimize(const geometry::Mesh& mesh,
                                       const OptimizationConfig& config);
    
    #ifdef MAKO_HAS_ONNX
    // ONNX-specific implementation
    std::unique_ptr<Ort::Session> ort_session_;
    std::unique_ptr<Ort::Env> ort_env_;
    std::vector<const char*> input_names_;
    std::vector<const char*> output_names_;
    
    OrientationResult run_inference(const std::vector<float>& features,
                                   const std::vector<geometry::Matrix3x3>& orientations,
                                   const OptimizationConfig& config);
    #endif
};

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

/**
 * @brief Create default optimization config for different use cases
 */
OptimizationConfig create_optimization_config(const std::string& preset = "balanced");

/**
 * @brief Load printer-specific optimization settings
 */
OptimizationConfig load_printer_config(const std::string& printer_model);

/**
 * @brief Validate orientation configuration
 */
bool validate_config(const OptimizationConfig& config, std::string& error_message);

/**
 * @brief Generate uniform sphere sampling for orientation candidates
 */
std::vector<geometry::Matrix3x3> generate_sphere_sampling(int count = 16);

} // namespace mako::ai