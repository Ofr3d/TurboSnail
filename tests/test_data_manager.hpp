/**
 * @file test_data_manager.hpp
 * @brief Comprehensive test data management and fixtures for TurboSnail
 *
 * This module provides structured test data management, fixture generation,
 * and data organization for reliable and repeatable testing.
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <filesystem>
#include <fstream>
#include <random>
#include <chrono>
#include <iomanip>
#include <sstream>

#include "testing_framework.hpp"

namespace turbo_snail {
namespace testing {

/**
 * @brief Test data categories
 */
enum class TestDataType {
    MESH_DATA,           // 3D mesh data for various formats
    CONFIGURATION_DATA,  // Printer and material configurations
    GCODE_DATA,          // G-code samples and validation data
    BENCHMARK_DATA,      // Performance benchmark datasets
    STRESS_TEST_DATA,    // Large datasets for stress testing
    EDGE_CASE_DATA,      // Unusual edge case scenarios
    REFERENCE_DATA,      // Known good results for validation
    PERFORMANCE_DATA     // Performance metrics and baselines
};

/**
 * @brief Test fixture types
 */
enum class FixtureType {
    SIMPLE_MESH,         // Basic geometric shapes
    COMPLEX_MESH,        // Detailed models with various features
    LARGE_MESH,          // High-polycount models for performance testing
    BROKEN_MESH,         // Models with issues for error handling
    MULTI_MATERIAL,      // Models requiring multi-material support
    ANIMATED_MESH,       // Time-based or sequential models
    EMPTY_MESH,          // Edge case: no geometry
    INVALID_MESH         // Corrupted or invalid mesh data
};

/**
 * @brief Test data metadata
 */
struct TestDataMetadata {
    std::string name;
    std::string description;
    TestDataType type;
    size_t size_bytes;
    std::string file_format;
    std::vector<std::string> tags;
    std::chrono::system_clock::time_point created_date;
    std::string checksum;
    bool is_reference;

    TestDataMetadata() : type(TestDataType::MESH_DATA), size_bytes(0),
                         is_reference(false) {}
};

/**
 * @brief Test fixture configuration
 */
struct FixtureConfig {
    FixtureType type;
    size_t triangle_count;
    float bounding_box_size;
    bool include_normals;
    bool include_uv_coords;
    bool include_vertex_colors;
    bool manifold_required;
    float corruption_level;  // 0.0 = clean, 1.0 = highly corrupted

    FixtureConfig() : type(FixtureType::SIMPLE_MESH), triangle_count(1000),
                     bounding_box_size(100.0f), include_normals(true),
                     include_uv_coords(false), include_vertex_colors(false),
                     manifold_required(true), corruption_level(0.0f) {}
};

/**
 * @brief Test data structure
 */
struct TestData {
    TestDataMetadata metadata;
    std::vector<uint8_t> binary_data;
    std::string text_data;
    std::vector<float> vertex_data;
    std::vector<uint32_t> index_data;
    std::unordered_map<std::string, std::string> properties;

    TestData() = default;

    bool is_valid() const {
        return !metadata.name.empty() &&
               (!binary_data.empty() || !text_data.empty() || !vertex_data.empty());
    }

    size_t get_memory_usage() const {
        size_t total = binary_data.size() + text_data.size();
        total += vertex_data.size() * sizeof(float);
        total += index_data.size() * sizeof(uint32_t);
        return total;
    }
};

/**
 * @brief Test data manager class
 */
class TestDataManager {
public:
    TestDataManager();
    ~TestDataManager();

    // Singleton access
    static TestDataManager& get_instance();

    // Test data management
    bool initialize(const std::string& base_directory = "test_data");
    bool cleanup();
    bool validate_integrity();

    // Fixture generation
    TestData create_fixture(const FixtureConfig& config);
    std::vector<TestData> create_fixture_suite(const std::vector<FixtureConfig>& configs);

    // Data loading and saving
    TestData load_test_data(const std::string& data_name);
    bool save_test_data(const TestData& data, const std::string& filename);
    bool import_reference_data(const std::string& source_path);

    // Data querying
    std::vector<TestDataMetadata> list_data_by_type(TestDataType type);
    std::vector<TestDataMetadata> list_data_by_tag(const std::string& tag);
    TestData find_data_by_name(const std::string& name);
    std::vector<TestData> get_reference_data_for_test(const std::string& test_name);

    // Data generation
    TestData generate_random_mesh(const FixtureConfig& config);
    TestData generate_primitives(const std::string& primitive_type, size_t subdivisions = 3);
    TestData generate_benchmark_dataset(size_t complexity_level);
    TestData generate_stress_test_data(size_t scale_factor);

    // Validation and verification
    bool validate_test_data(const TestData& data);
    bool verify_data_integrity(const TestData& data);
    bool compare_with_reference(const TestData& test_data, const TestData& reference_data, float tolerance = 1e-6f);

    // Performance testing data
    TestData create_performance_benchmark_data();
    TestData create_memory_profiling_data();
    TestData create_concurrent_test_data(size_t thread_count);

    // Edge cases and special scenarios
    TestData create_empty_dataset();
    TestData create_corrupted_data(float corruption_level);
    TestData create_extreme_value_dataset();
    TestData create_degenerate_geometry();

    // Configuration data
    TestData create_printer_profile(const std::string& printer_type);
    TestData create_material_profile(const std::string& material_type);
    TestData create_quality_preset(const std::string& quality_level);

    // G-code test data
    TestData create_gcode_sample(const std::string& pattern_type);
    TestData create_gcode_validation_suite();
    TestData create_movement_patterns();

    // Management utilities
    void optimize_storage();
    void compress_old_data();
    void generate_data_catalog();
    void export_data_manifest();

    // Statistics and reporting
    size_t get_total_data_size();
    size_t get_data_count_by_type(TestDataType type);
    std::unordered_map<std::string, size_t> get_storage_statistics();
    std::string generate_data_report();

private:
    // Core data storage
    std::unordered_map<std::string, TestData> test_data_store_;
    std::unordered_map<std::string, TestDataMetadata> metadata_store_;
    std::string base_directory_;
    std::filesystem::path data_path_;

    // Data generation utilities
    std::mt19937 random_generator_;
    std::uniform_real_distribution<float> float_distribution_;

    // Caching and optimization
    std::unordered_map<std::string, TestData> cache_;
    size_t cache_size_limit_;

    // Reference data management
    std::unordered_map<std::string, std::vector<TestData>> reference_data_map_;

    // Private helper methods
    std::string generate_checksum(const TestData& data);
    std::string generate_data_filename(const TestDataMetadata& metadata);
    bool load_from_disk(const std::string& filename);
    bool save_to_disk(const TestData& data, const std::string& filename);
    TestDataMetadata create_metadata(const std::string& name, TestDataType type, const std::string& description = "");

    // Mesh generation helpers
    std::vector<float> generate_cube_vertices(float size);
    std::vector<float> generate_sphere_vertices(float radius, size_t subdivisions);
    std::vector<float> generate_cylinder_vertices(float radius, float height, size_t segments);
    std::vector<uint32_t> generate_cube_indices();
    std::vector<uint32_t> generate_sphere_indices(size_t subdivisions);
    std::vector<uint32_t> generate_cylinder_indices(size_t segments);

    // Data corruption simulation
    void corrupt_data(TestData& data, float corruption_level);
    void add_noise(std::vector<float>& data, float noise_level);
    void remove_random_elements(std::vector<uint8_t>& data, float removal_rate);

    // File format handlers
    bool export_as_stl(const TestData& data, const std::string& filename);
    bool export_as_obj(const TestData& data, const std::string& filename);
    bool export_as_ply(const TestData& data, const std::string& filename);
    TestData import_from_stl(const std::string& filename);
    TestData import_from_obj(const std::string& filename);

    // Utility methods
    void ensure_directory_exists(const std::filesystem::path& path);
    std::string get_type_string(TestDataType type);
    TestDataType get_type_from_string(const std::string& type_str);
    void log_operation(const std::string& operation, bool success);

    // Performance monitoring
    std::chrono::steady_clock::time_point last_operation_time_;
    void track_performance(const std::string& operation);
};

/**
 * @brief Test fixture builder for common test scenarios
 */
class TestFixtureBuilder {
public:
    TestFixtureBuilder(TestDataManager& manager);

    // Standard test fixtures
    TestData build_benchy_fixture();           // Classic 3D Benchy
    TestData build_calibration_fixture();      // Calibration models
    TestData build_torture_test_fixture();    // Torture test models
    TestData build_artistic_fixture();        // Artistic models
    TestData build_mechanical_fixture();      // Mechanical parts

    // Performance fixtures
    TestData build_small_performance_fixture();   // ~1K triangles
    TestData build_medium_performance_fixture();  // ~50K triangles
    TestData build_large_performance_fixture();   // ~500K triangles
    TestData build_huge_performance_fixture();    // ~1M+ triangles

    // Specialized fixtures
    TestData build_multi_material_fixture();
    TestData build_overhang_test_fixture();
    TestData build_bridge_test_fixture();
    TestData build_detail_test_fixture();
    TestData build_surface_quality_fixture();

    // Error handling fixtures
    TestData build_non_manifold_fixture();
    TestData build_inverted_normals_fixture();
    TestData build_zero_area_faces_fixture();
    TestData build_duplicate_vertices_fixture();
    TestData build_missing_faces_fixture();

    // Benchmarking fixture sets
    std::vector<TestData> build_comprehensive_benchmark_suite();
    std::vector<TestData> build_regression_test_suite();
    std::vector<TestData> build_validation_suite();

private:
    TestDataManager& data_manager_;

    // Helper methods
    TestData load_or_create_fixture(const std::string& name, std::function<TestData()> creator);
    std::vector<float> apply_mesh_transformations(const std::vector<float>& vertices, const std::unordered_map<std::string, float>& transforms);
};

/**
 * @brief Test data validation system
 */
class TestDataValidator {
public:
    struct ValidationResult {
        bool is_valid;
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
        std::unordered_map<std::string, float> metrics;

        ValidationResult() : is_valid(true) {}
    };

    static ValidationResult validate_mesh_data(const TestData& data);
    static ValidationResult validate_configuration_data(const TestData& data);
    static ValidationResult validate_gcode_data(const TestData& data);
    static ValidationResult validate_reference_data(const TestData& data);

    static bool check_manifold_property(const std::vector<float>& vertices, const std::vector<uint32_t>& indices);
    static bool check_water_tightness(const std::vector<float>& vertices, const std::vector<uint32_t>& indices);
    static bool check_face_orientation(const std::vector<float>& vertices, const std::vector<uint32_t>& indices);
    static bool check_degenerate_faces(const std::vector<float>& vertices, const std::vector<uint32_t>& indices);
    static bool check_duplicate_vertices(const std::vector<float>& vertices, float tolerance = 1e-6f);

    static std::unordered_map<std::string, float> calculate_mesh_metrics(const std::vector<float>& vertices, const std::vector<uint32_t>& indices);
    static std::unordered_map<std::string, float> calculate_performance_metrics(const TestData& data);

private:
    static float calculate_mesh_volume(const std::vector<float>& vertices, const std::vector<uint32_t>& indices);
    static float calculate_surface_area(const std::vector<float>& vertices, const std::vector<uint32_t>& indices);
    static size_t count_boundary_edges(const std::vector<uint32_t>& indices);
    static std::vector<size_t> find_isolated_vertices(const std::vector<uint32_t>& indices);
};

/**
 * @brief Test data catalog and search system
 */
class TestDataCatalog {
public:
    struct SearchQuery {
        TestDataType type;
        std::vector<std::string> tags;
        size_t min_size_bytes;
        size_t max_size_bytes;
        std::string name_pattern;
        bool reference_only;

        SearchQuery() : type(TestDataType::MESH_DATA), min_size_bytes(0),
                       max_size_bytes(std::numeric_limits<size_t>::max()),
                       reference_only(false) {}
    };

    TestDataCatalog(TestDataManager& manager);

    std::vector<TestDataMetadata> search(const SearchQuery& query);
    std::vector<TestDataMetadata> get_similar_data(const TestData& reference, float similarity_threshold = 0.8f);
    std::vector<TestDataMetadata> get_frequently_used_data(size_t usage_threshold = 10);

    void update_usage_stats(const std::string& data_name);
    void generate_popularity_report();
    void suggest_optimizations();

private:
    TestDataManager& data_manager_;
    std::unordered_map<std::string, size_t> usage_statistics_;

    float calculate_similarity(const TestData& data1, const TestData& data2);
    std::vector<std::string> extract_keywords(const std::string& text);
};

/**
 * @brief Convenience functions for common test data operations
 */
namespace test_data {
    TestData create_standard_test_mesh();
    TestData create_performance_test_mesh(size_t complexity);
    TestData create_error_test_mesh(const std::string& error_type);
    std::vector<TestData> create_comprehensive_test_suite();

    bool setup_test_environment();
    bool cleanup_test_environment();
    bool validate_test_data_integrity();

    TestData get_reference_data(const std::string& test_name);
    void register_test_data_usage(const std::string& data_name);
    std::string generate_test_report();
}

} // namespace testing
} // namespace turbo_snail