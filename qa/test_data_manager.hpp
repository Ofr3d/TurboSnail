/**
 * @file test_data_manager.hpp
 * @brief Test data management system for TurboSnail QA framework
 */

#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <functional>

namespace turbo_snail {
namespace qa {

/**
 * @brief Test data categories
 */
enum class TestDataType {
    GEOMETRIC,       // Geometric test models
    PERFORMANCE,     // Performance benchmark models
    EDGE_CASE,       // Edge case scenarios
    REAL_WORLD,      // Real-world user models
    STRESS_TEST,     // Stress test data
    VALIDATION,      // Validation datasets
    BENCHMARK        // Standardized benchmarks
};

/**
 * @brief Test data metadata
 */
struct TestDataMetadata {
    std::string name;
    std::string description;
    TestDataType type;
    std::string file_path;
    size_t file_size_bytes = 0;

    // Geometric properties
    size_t triangle_count = 0;
    size_t vertex_count = 0;
    double bounding_box_volume = 0.0;
    double surface_area = 0.0;

    // Complexity metrics
    double geometric_complexity = 0.0;  // 0-1 scale
    double manifold_quality = 0.0;       // 0-1 scale
    bool is_watertight = false;

    // Performance characteristics
    double expected_processing_time_ms = 0.0;
    double expected_memory_usage_mb = 0.0;
    double difficulty_level = 0.0;        // 0-1 scale

    // Usage metadata
    int usage_count = 0;
    std::string last_used_test;
    double average_success_rate = 0.0;
    std::vector<std::string> compatible_tests;

    // Validation data
    std::unordered_map<std::string, double> expected_results;
    std::unordered_map<std::string, std::string> validation_criteria;

    // Timestamp
    std::chrono::system_clock::time_point created_time;
    std::chrono::system_clock::time_point last_modified;
};

/**
 * @brief Test data collection
 */
struct TestDataCollection {
    std::string name;
    std::string description;
    std::vector<TestDataMetadata> datasets;
    std::unordered_map<std::string, std::string> tags;

    // Collection properties
    size_t total_size_bytes = 0;
    size_t total_triangles = 0;
    double total_processing_time_ms = 0.0;

    // Usage statistics
    int collection_usage_count = 0;
    double collection_success_rate = 0.0;
    std::chrono::system_clock::time_point last_used;
};

/**
 * @brief Test data generator interface
 */
class TestDataGenerator {
public:
    virtual ~TestDataGenerator() = default;

    // Generation methods
    virtual TestDataMetadata generate_cube(double size = 10.0) = 0;
    virtual TestDataMetadata generate_sphere(double radius = 5.0, int segments = 32) = 0;
    virtual TestDataMetadata generate_cylinder(double radius = 5.0, double height = 10.0) = 0;
    virtual TestDataMetadata generate_torus(double major_radius = 10.0, double minor_radius = 3.0) = 0;
    virtual TestDataMetadata generate_complex_mesh(int complexity = 1000) = 0;
    virtual TestDataMetadata generate_degenerate_mesh() = 0;
    virtual TestDataMetadata generate_non_manifold_mesh() = 0;
    virtual TestDataMetadata generate_large_mesh(size_t target_triangles = 100000) = 0;

    // Custom generation
    virtual TestDataMetadata generate_custom_mesh(const std::string& description, std::function<void(std::ofstream&)> generator) = 0;
};

/**
 * @brief STL test data generator
 */
class STLTestDataGenerator : public TestDataGenerator {
public:
    STLTestDataGenerator(const std::string& output_directory);
    ~STLTestDataGenerator() override = default;

    // TestDataGenerator implementation
    TestDataMetadata generate_cube(double size = 10.0) override;
    TestDataMetadata generate_sphere(double radius = 5.0, int segments = 32) override;
    TestDataMetadata generate_cylinder(double radius = 5.0, double height = 10.0) override;
    TestDataMetadata generate_torus(double major_radius = 10.0, double minor_radius = 3.0) override;
    TestDataMetadata generate_complex_mesh(int complexity = 1000) override;
    TestDataMetadata generate_degenerate_mesh() override;
    TestDataMetadata generate_non_manifold_mesh() override;
    TestDataMetadata generate_large_mesh(size_t target_triangles = 100000) override;
    TestDataMetadata generate_custom_mesh(const std::string& description, std::function<void(std::ofstream&)> generator) override;

private:
    std::string output_directory_;
    std::vector<std::string> generated_files_;

    // Utility methods
    std::string generate_unique_filename(const std::string& prefix);
    void write_stl_header(std::ofstream& file, uint32_t triangle_count);
    void write_triangle(std::ofstream& file,
                       float nx, float ny, float nz,
                       float v1x, float v1y, float v1z,
                       float v2x, float v2y, float v2z,
                       float v3x, float v3y, float v3z,
                       uint16_t attribute = 0);
    TestDataMetadata create_metadata(const std::string& name, const std::string& path, size_t triangles);
};

/**
 * @brief Test data validator
 */
class TestDataValidator {
public:
    // Validation methods
    static bool validate_stl_file(const std::string& file_path);
    static bool validate_mesh_watertight(const std::string& file_path);
    static bool validate_mesh_manifold(const std::string& file_path);
    static bool validate_no_degenerate_triangles(const std::string& file_path);
    static bool validate_bounding_box(const std::string& file_path, double expected_size);

    // Quality assessment
    static double assess_mesh_quality(const std::string& file_path);
    static double assess_geometric_complexity(const std::string& file_path);
    static size_t count_triangles(const std::string& file_path);
    static size_t count_vertices(const std::string& file_path);

    // File validation
    static bool file_exists_and_readable(const std::string& file_path);
    static bool file_size_within_limits(const std::string& file_path, size_t max_size_mb = 100);
    static bool file_format_valid(const std::string& file_path);
};

/**
 * @brief Test data manager
 */
class TestDataManager {
public:
    TestDataManager(const std::string& base_directory = "test_data");
    ~TestDataManager();

    // Initialization
    bool initialize();
    bool create_default_collections();

    // Data management
    bool add_test_data(const TestDataMetadata& metadata);
    bool remove_test_data(const std::string& name);
    TestDataMetadata get_test_data(const std::string& name) const;
    std::vector<TestDataMetadata> get_test_data_by_type(TestDataType type) const;
    std::vector<TestDataMetadata> get_test_data_by_complexity(double min_complexity, double max_complexity) const;

    // Collection management
    bool create_collection(const TestDataCollection& collection);
    TestDataCollection get_collection(const std::string& name) const;
    std::vector<TestDataCollection> get_all_collections() const;

    // Test data retrieval
    std::string get_test_data_path(const std::string& name) const;
    std::vector<std::string> get_test_data_for_test(const std::string& test_name) const;
    TestDataMetadata find_best_test_data(TestDataType type, double required_complexity) const;

    // Usage tracking
    void record_usage(const std::string& data_name, const std::string& test_name, bool success);
    void update_success_rate(const std::string& data_name, bool success);
    std::vector<TestDataMetadata> get_most_used_data(int count = 10) const;
    std::vector<TestDataMetadata> get_problematic_data(double max_failure_rate = 0.1) const;

    // Search and filtering
    std::vector<TestDataMetadata> search_by_tag(const std::string& tag) const;
    std::vector<TestDataMetadata> search_by_size_range(size_t min_size, size_t max_size) const;
    std::vector<TestDataMetadata> search_by_triangle_count(size_t min_triangles, size_t max_triangles) const;

    // Statistics and reporting
    size_t get_total_test_data_count() const;
    size_t get_total_test_data_size() const;
    double get_average_success_rate() const;
    std::unordered_map<TestDataType, int> get_data_type_distribution() const;
    std::string generate_usage_report() const;

    // Data generation
    std::unique_ptr<TestDataGenerator> create_generator(TestDataType type);
    bool generate_test_suite();
    bool generate_benchmark_data();

    // Persistence
    bool save_metadata(const std::string& filename) const;
    bool load_metadata(const std::string& filename);
    bool export_collection(const std::string& collection_name, const std::string& export_path) const;
    bool import_collection(const std::string& import_path);

    // Maintenance
    bool validate_all_test_data();
    bool cleanup_unused_files(int days_unused = 30);
    bool update_metadata();

private:
    std::string base_directory_;
    std::unordered_map<std::string, TestDataMetadata> test_data_;
    std::unordered_map<std::string, TestDataCollection> collections_;
    std::unique_ptr<TestDataGenerator> generator_;

    // Internal methods
    std::string get_data_file_path(const std::string& name) const;
    bool load_default_metadata();
    bool setup_directory_structure();
    void index_existing_files();
    TestDataMetadata analyze_file(const std::string& file_path) const;

    // Utility
    static std::string data_type_to_string(TestDataType type);
    static TestDataType string_to_data_type(const std::string& type_str);
    static double calculate_complexity_score(const TestDataMetadata& metadata);
};

/**
 * @brief Predefined test data collections
 */
namespace TestDataCollections {
    // Basic geometric shapes
    extern TestDataCollection BASIC_SHAPES;

    // Performance benchmark models
    extern TestDataCollection PERFORMANCE_BENCHMARKS;

    // Edge case scenarios
    extern TestDataCollection EDGE_CASES;

    // Real-world models (3D Benchy, calibration objects)
    extern TestDataCollection REAL_WORLD_MODELS;

    // Stress test data
    extern TestDataCollection STRESS_TEST_DATA;

    // Quality validation datasets
    extern TestDataCollection VALIDATION_DATASETS;

    // Industry standard benchmarks
    extern TestDataCollection INDUSTRY_BENCHMARKS;
}

/**
 * @brief Test data utilities
 */
class TestDataUtils {
public:
    // File operations
    static bool copy_test_data(const std::string& source, const std::string& destination);
    static bool compress_test_data(const std::string& source_path, const std::string& archive_path);
    static bool extract_test_data(const std::string& archive_path, const std::string& destination);

    // Hash generation
    static std::string generate_file_hash(const std::string& file_path);
    static std::string generate_content_hash(const std::vector<uint8_t>& data);

    // Format conversion
    static bool convert_stl_to_obj(const std::string& stl_path, const std::string& obj_path);
    static bool convert_obj_to_stl(const std::string& obj_path, const std::string& stl_path);

    // Quality analysis
    static double calculate_mesh_complexity(const std::string& file_path);
    static bool is_manifold(const std::string& file_path);
    static std::vector<std::string> analyze_mesh_issues(const std::string& file_path);

private:
    TestDataUtils() = delete;  // Static class
};

} // namespace qa
} // namespace turbo_snail