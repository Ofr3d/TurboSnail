/**
 * @file test_data_generation_system.hpp
 * @brief Comprehensive test data generation and management system for TurboSnail
 *
 * This module provides intelligent test data generation with:
 * - Synthetic model generation with controlled complexity
 * - Real-world model processing and validation
 * - Edge case and boundary condition creation
 * - Performance benchmark dataset generation
 * - Multi-material test scenario creation
 * - Error condition and failure scenario generation
 * - Regression validation datasets
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <functional>
#include <random>
#include <fstream>
#include <filesystem>
#include <algorithm>

#include "testing_framework.hpp"
#include "../engine/geometry/geometry_types.hpp"
#include "../engine/slice_engine.hpp"
#include "../input/multi_format_loader.hpp"
#include "../config/gcode/print_config.hpp"

namespace turbo_snail {
namespace testing {

/**
 * @brief Test data categories
 */
enum class TestDataCategory {
    GEOMETRIC_MODELS,        // 3D models of various geometric complexity
    PERFORMANCE_MODELS,      // Models designed for performance testing
    EDGE_CASE_MODELS,        // Models that test edge cases and boundaries
    ERROR_SCENARIO_DATA,     // Data designed to trigger error conditions
    REGRESSION_VALIDATION,   // Data for regression testing
    REAL_WORLD_SAMPLES,      // Real-world model samples
    BENCHMARK_DATASETS,      // Large datasets for benchmarking
    MULTI_MATERIAL_DATA,      // Data for multi-material testing
    CONFIGURATION_DATA        // Configuration and profile test data
};

/**
 * @brief Model complexity levels
 */
enum class ModelComplexity {
    SIMPLE,                  // Basic shapes, low triangle count (<1K)
    MEDIUM,                  // Moderate complexity (1K-10K triangles)
    COMPLEX,                 // High complexity (10K-100K triangles)
    VERY_COMPLEX,            // Very high complexity (100K-1M triangles)
    ULTRA_COMPLEX,           // Ultra high complexity (>1M triangles)
    EXTREME_COMPLEXITY       // Stress testing (>10M triangles)
};

/**
 * @brief Geometric model characteristics
 */
struct ModelCharacteristics {
    size_t triangle_count;
    size_t vertex_count;
    double bounding_box_volume;
    double surface_area;
    double volume;
    bool is_manifold;
    bool is_watertight;
    size_t hole_count;
    size_t separate_parts_count;
    double geometric_complexity_score;
    std::vector<std::string> geometric_features;

    ModelCharacteristics() : triangle_count(0), vertex_count(0), bounding_box_volume(0),
                           surface_area(0), volume(0), is_manifold(false),
                           is_watertight(false), hole_count(0), separate_parts_count(0),
                           geometric_complexity_score(0) {}
};

/**
 * @brief Test data generation configuration
 */
struct TestDataGenerationConfig {
    TestDataCategory category;
    ModelComplexity complexity;
    size_t model_count;
    std::string output_directory;
    std::string file_format;
    bool include_metadata;
    bool generate_variants;
    bool validate_output;
    std::unordered_map<std::string, std::string> custom_parameters;

    TestDataGenerationConfig() : category(TestDataCategory::GEOMETRIC_MODELS),
                                complexity(ModelComplexity::MEDIUM),
                                model_count(1),
                                output_directory("generated_test_data"),
                                file_format("stl"),
                                include_metadata(true),
                                generate_variants(true),
                                validate_output(true) {}
};

/**
 * @brief Generated test dataset
 */
struct GeneratedDataset {
    std::string dataset_id;
    std::string dataset_name;
    TestDataCategory category;
    std::chrono::system_clock::time_point generation_time;
    std::vector<std::string> generated_files;
    std::vector<ModelCharacteristics> model_characteristics;
    std::unordered_map<std::string, std::string> generation_parameters;
    std::unordered_map<std::string, double> performance_metrics;

    void save_manifest(const std::string& filename);
    void load_manifest(const std::string& filename);
    bool validate_dataset_integrity() const;
    double calculate_total_file_size_mb() const;
};

/**
 * @brief Geometric model generator
 */
class GeometricModelGenerator {
public:
    static geometry::Mesh generate_cube(double size = 10.0);
    static geometry::Mesh generate_sphere(double radius = 5.0, int resolution = 20);
    static geometry::Mesh generate_cylinder(double radius = 5.0, double height = 10.0, int resolution = 20);
    static geometry::Mesh generate_cone(double radius = 5.0, double height = 10.0, int resolution = 20);
    static geometry::Mesh generate_torus(double major_radius = 8.0, double minor_radius = 3.0, int resolution = 20);
    static geometry::Mesh generate_prism(int sides = 6, double radius = 5.0, double height = 10.0);
    static geometry::Mesh generate_pyramid(int sides = 4, double base_size = 10.0, double height = 10.0);

    static geometry::Mesh generate_fractal_cube(int iterations = 3, double size = 10.0);
    static geometry::Mesh generate_lattice_structure(double cell_size = 2.0, double thickness = 0.5);
    static geometry::Mesh generate_voronoi_pattern(int site_count = 50, double bounds = 10.0);
    static geometry::Mesh generate_noise_displacement_mesh(const geometry::Mesh& base_mesh, double noise_amplitude = 0.5);

    static geometry::Mesh generate_stress_test_model(ModelComplexity complexity);
    static geometry::Mesh generate_manifold_validation_model();
    static geometry::Mesh generate_non_manifold_model();
    static geometry::Mesh generate_thin_wall_model(double wall_thickness = 0.1);
    static geometry::Mesh generate_overhang_model(double overhang_angle = 45.0);

private:
    static void add_cube_faces(geometry::Mesh& mesh, const geometry::Point3D& min, const geometry::Point3D& max);
    static void subdivide_triangle(geometry::Mesh& mesh, size_t v1, size_t v2, size_t v3, int depth);
    static std::vector<geometry::Point3D> generate_circle_points(double radius, int resolution, double z = 0.0);
    static geometry::Point3D generate_random_displacement(double amplitude);
};

/**
 * @brief Performance benchmark model generator
 */
class PerformanceBenchmarkGenerator {
public:
    static geometry::Mesh generate_benchmark_mesh(ModelComplexity complexity);
    static std::vector<geometry::Mesh> generate_benchmark_suite(const std::vector<ModelComplexity>& complexities);
    static geometry::Mesh generate_memory_efficiency_test_mesh();
    static geometry::Mesh generate_algorithmic_complexity_test_mesh();
    static geometry::Mesh generate_concurrent_processing_test_mesh();
    static geometry::Mesh generate_gpu_acceleration_test_mesh();

    static std::vector<geometry::Mesh> generate_scaling_test_models(size_t base_complexity = 1000, size_t steps = 10);
    static std::vector<geometry::Mesh> generate_resolution_test_models(int min_resolution = 10, int max_resolution = 100);

private:
    static size_t calculate_triangle_count_for_complexity(ModelComplexity complexity);
    static geometry::Mesh generate_grid_mesh(size_t x_divisions, size_t y_divisions, double size = 10.0);
    static geometry::Mesh generate_nested_spheres(int levels, double base_radius = 10.0);
};

/**
 * @brief Edge case and boundary condition generator
 */
class EdgeCaseGenerator {
public:
    static geometry::Mesh generate_zero_thickness_model();
    static geometry::Mesh generate_inverted_normals_model();
    static geometry::Mesh generate_duplicate_vertices_model();
    static geometry::Mesh generate_non_manifold_edges_model();
    static geometry::Mesh generate_isolated_vertices_model();
    static geometry::Mesh generate_degenerate_triangles_model();
    static geometry::Mesh generate_self_intersecting_model();
    static geometry::Mesh generate_extremely_large_model();
    static geometry::Mesh generate_extremely_small_model();
    static geometry::Mesh generate_high_aspect_ratio_model();

    static geometry::Mesh generate_boundary_value_test_mesh();
    static geometry::Mesh generate_floating_point_precision_test_mesh();
    static geometry::Mesh generate_coordinate_system_boundary_test_mesh();

private:
    static geometry::Mesh create_degenerate_triangle_mesh();
    static geometry::Mesh create_self_intersecting_cube();
    static geometry::Mesh create_duplicate_vertex_sphere();
};

/**
 * @brief Error scenario data generator
 */
class ErrorScenarioGenerator {
public:
    struct CorruptedFileData {
        std::string corruption_type;
        std::vector<uint8_t> corrupted_data;
        std::string expected_error_message;
    };

    static CorruptedFileData generate_corrupted_stl_file(const std::string& corruption_type);
    static CorruptedFileData generate_invalid_obj_file();
    static CorruptedFileData generate_malformed_3mf_file();
    static CorruptedFileData generate_incomplete_step_file();

    static std::string generate_invalid_gcode_command();
    static std::string generate_malformed_configuration();
    static std::string generate_out_of_range_parameter();

    static config::PrintConfig generate_invalid_print_config();
    static std::vector<geometry::Point3D> generate_invalid_vertex_data();
    static std::vector<size_t> generate_invalid_index_data();

private:
    static std::vector<uint8_t> corrupt_binary_data(const std::vector<uint8_t>& original, const std::string& corruption_type);
    static std::string generate_random_gibberish(size_t length);
    static std::string generate_oversized_number_string();
};

/**
 * @brief Multi-material test data generator
 */
class MultiMaterialDataGenerator {
public:
    struct MultiMaterialModel {
        geometry::Mesh mesh;
        std::vector<size_t> material_assignments;  // Material index per triangle
        std::vector<config::MaterialProfile> materials;
        std::vector<geometry::Point3D> material_change_points;
    };

    static MultiMaterialModel generate_multi_material_cube(int material_count = 2);
    static MultiMaterialModel generate_gradient_material_model(int material_count = 3);
    static MultiMaterialModel generate_pattern_material_model(const std::string& pattern_type);
    static MultiMaterialModel generate_layered_material_model(const std::vector<double>& layer_heights);

    static std::vector<MultiMaterialModel> generate_material_transition_test_models();
    static std::vector<MultiMaterialModel> generate_purge_tower_test_models();

private:
    static void assign_materials_by_height(MultiMaterialModel& model, int material_count);
    static void assign_materials_by_pattern(MultiMaterialModel& model, const std::string& pattern);
    static config::MaterialProfile create_test_material(int index);
};

/**
 * @brief Real-world simulation data generator
 */
class RealWorldSimulationGenerator {
public:
    static geometry::Mesh generate_benchy_model();                    // Classic 3D benchmark
    static geometry::Mesh generate_calicube_model();                  // Calibration cube
    static geometry::Mesh generate_torture_test_model();              // Torture test
    static geometry::Mesh generate_articulated_model();               // Articulated/jointed model
    static geometry::Mesh generate_architectural_model();             // Building/structure model
    static geometry::Mesh generate_mechanical_part_model();          // Mechanical component
    static geometry::Mesh generate_organic_shape_model();            // Organic/natural shape
    static geometry::Mesh generate_textured_surface_model();          // Surface with textures

    static std::vector<geometry::Mesh> generate_user_workflow_models();
    static std::vector<geometry::Mesh> generate_production_scenario_models();

private:
    static geometry::Mesh generate_simple_benchy();
    static geometry::Mesh generate_complex_mechanism();
    static geometry::Mesh generate_architectural_element();
};

/**
 * @brief Test data validation system
 */
class TestDataValidator {
public:
    static bool validate_mesh_integrity(const geometry::Mesh& mesh);
    static bool validate_manifold_properties(const geometry::Mesh& mesh);
    static bool validate_file_format_compatibility(const std::string& file_path, const std::string& expected_format);
    static bool validate_model_characteristics(const geometry::Mesh& mesh, const ModelCharacteristics& expected);

    static ModelCharacteristics analyze_mesh_characteristics(const geometry::Mesh& mesh);
    static std::vector<std::string> identify_mesh_issues(const geometry::Mesh& mesh);
    static double calculate_mesh_quality_score(const geometry::Mesh& mesh);

    static bool validate_dataset_completeness(const GeneratedDataset& dataset);
    static bool validate_performance_characteristics(const geometry::Mesh& mesh, ModelComplexity expected_complexity);

private:
    static bool check_triangle_orientation(const geometry::Mesh& mesh);
    static bool check_vertex_connectivity(const geometry::Mesh& mesh);
    static bool check_boundary_edges(const geometry::Mesh& mesh);
    static double calculate_aspect_ratio(const geometry::Triangle& triangle);
};

/**
 * @brief Comprehensive test data generation system
 */
class TestDataGenerationSystem {
public:
    TestDataGenerationSystem();
    ~TestDataGenerationSystem();

    // Generation methods
    GeneratedDataset generate_test_dataset(const TestDataGenerationConfig& config);
    std::vector<geometry::Mesh> generate_model_suite(const std::vector<TestDataCategory>& categories);
    geometry::Mesh generate_specific_model(TestDataCategory category, ModelComplexity complexity);

    // Bulk generation
    GeneratedDataset generate_comprehensive_test_suite();
    GeneratedDataset generate_regression_validation_dataset();
    GeneratedDataset generate_performance_benchmark_dataset();
    GeneratedDataset generate_edge_case_test_dataset();

    // Dataset management
    void save_dataset(const GeneratedDataset& dataset);
    GeneratedDataset load_dataset(const std::string& dataset_id);
    std::vector<GeneratedDataset> get_available_datasets() const;
    bool delete_dataset(const std::string& dataset_id);

    // Configuration
    void set_output_directory(const std::string& directory) { output_directory_ = directory; }
    void set_default_file_format(const std::string& format) { default_format_ = format; }
    void enable_auto_validation(bool enable) { auto_validation_enabled_ = enable; }

    // Statistics and analysis
    std::unordered_map<std::string, size_t> get_generation_statistics() const;
    std::vector<std::string> get_most_used_models() const;
    double calculate_generation_efficiency() const;

    // Quality control
    bool validate_generated_data(const GeneratedDataset& dataset);
    std::vector<std::string> identify_quality_issues(const GeneratedDataset& dataset);
    void optimize_generation_parameters();

private:
    // Configuration
    std::string output_directory_;
    std::string default_format_;
    bool auto_validation_enabled_;

    // Dataset storage
    std::unordered_map<std::string, GeneratedDataset> datasets_;
    std::vector<std::string> generation_history_;

    // Statistics
    std::unordered_map<std::string, size_t> generation_stats_;
    std::chrono::system_clock::time_point last_generation_time_;

    // Random number generation
    mutable std::mt19937 rng_;

    // Internal methods
    void initialize_output_directory();
    std::string generate_unique_dataset_id();
    std::string generate_model_filename(const std::string& dataset_id, size_t model_index);
    void save_mesh_to_file(const geometry::Mesh& mesh, const std::string& filename, const std::string& format);
    geometry::Mesh load_mesh_from_file(const std::string& filename);

    // Generation helpers
    geometry::Mesh generate_model_by_category(TestDataCategory category, ModelComplexity complexity);
    std::vector<ModelCharacteristics> calculate_dataset_characteristics(const std::vector<geometry::Mesh>& models);
    void update_generation_statistics(const GeneratedDataset& dataset);

    // Quality assurance
    void perform_quality_validation(GeneratedDataset& dataset);
    void log_generation_metrics(const GeneratedDataset& dataset);
    void optimize_for_target_platform();

    // File management
    void cleanup_temporary_files();
    void compress_dataset(const GeneratedDataset& dataset);
    std::string calculate_file_hash(const std::string& filename);
};

/**
 * @brief Test data catalog system
 */
class TestDataCatalog {
public:
    struct CatalogEntry {
        std::string dataset_id;
        std::string dataset_name;
        TestDataCategory category;
        ModelComplexity complexity;
        size_t model_count;
        double total_size_mb;
        std::chrono::system_clock::time_point creation_date;
        std::vector<std::string> tags;
        std::string description;
        std::unordered_map<std::string, std::string> metadata;
    };

    static void add_to_catalog(const CatalogEntry& entry);
    static std::vector<CatalogEntry> search_catalog(const std::string& query);
    static std::vector<CatalogEntry> get_datasets_by_category(TestDataCategory category);
    static std::vector<CatalogEntry> get_datasets_by_complexity(ModelComplexity complexity);
    static bool remove_from_catalog(const std::string& dataset_id);
    static void save_catalog(const std::string& filename);
    static void load_catalog(const std::string& filename);

private:
    static std::vector<CatalogEntry> catalog_entries_;
    static std::string catalog_filename_;
};

/**
 * @brief Global test data generation system instance
 */
extern TestDataGenerationSystem g_test_data_generation_system;

/**
 * @brief Convenience functions for test data generation
 */
GeneratedDataset generate_test_data(const TestDataGenerationConfig& config);
geometry::Mesh generate_test_model(TestDataCategory category, ModelComplexity complexity);
std::vector<geometry::Mesh> generate_benchmark_models();
std::vector<geometry::Mesh> generate_edge_case_models();
bool validate_test_data(const GeneratedDataset& dataset);

} // namespace testing
} // namespace turbo_snail