/**
 * @file test_data_manager.cpp
 * @brief Implementation of comprehensive test data management and fixtures
 */

#include "test_data_manager.hpp"
#include "../utils/logging.hpp"
#include "../utils/file_io_utils.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <numeric>
#include <set>

namespace turbo_snail {
namespace testing {

// TestDataManager Implementation

TestDataManager::TestDataManager()
    : random_generator_(std::chrono::steady_clock::now().time_since_epoch().count()),
      float_distribution_(-1.0f, 1.0f),
      cache_size_limit_(1024 * 1024 * 100) { // 100MB cache limit
    last_operation_time_ = std::chrono::steady_clock::now();
}

TestDataManager::~TestDataManager() {
    cleanup();
}

TestDataManager& TestDataManager::get_instance() {
    static TestDataManager instance;
    return instance;
}

bool TestDataManager::initialize(const std::string& base_directory) {
    try {
        base_directory_ = base_directory;
        data_path_ = std::filesystem::path(base_directory);

        ensure_directory_exists(data_path_);
        ensure_directory_exists(data_path_ / "meshes");
        ensure_directory_exists(data_path_ / "configurations");
        ensure_directory_exists(data_path_ / "gcode");
        ensure_directory_exists(data_path_ / "benchmarks");
        ensure_directory_exists(data_path_ / "reference");

        LOG_INFO("TestDataManager initialized successfully");
        return true;
    }
    catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize TestDataManager: " + std::string(e.what()));
        return false;
    }
}

bool TestDataManager::cleanup() {
    try {
        // Clear all data stores
        test_data_store_.clear();
        metadata_store_.clear();
        cache_.clear();
        reference_data_map_.clear();

        // Clean up temporary files
        for (const auto& entry : std::filesystem::directory_iterator(data_path_ / "temp")) {
            std::filesystem::remove_all(entry.path());
        }

        LOG_INFO("TestDataManager cleanup completed");
        return true;
    }
    catch (const std::exception& e) {
        LOG_ERROR("Failed to cleanup TestDataManager: " + std::string(e.what()));
        return false;
    }
}

bool TestDataManager::validate_integrity() {
    bool all_valid = true;

    for (const auto& [name, data] : test_data_store_) {
        if (!validate_test_data(data)) {
            LOG_WARNING("Invalid test data found: " + name);
            all_valid = false;
        }
    }

    LOG_INFO("Data integrity validation: " + std::string(all_valid ? "PASSED" : "FAILED"));
    return all_valid;
}

TestData TestDataManager::create_fixture(const FixtureConfig& config) {
    track_performance("create_fixture");

    TestData data;
    data.metadata = create_metadata("fixture_" + std::to_string(random_generator_()),
                                   TestDataType::MESH_DATA,
                                   "Generated test fixture");

    switch (config.type) {
        case FixtureType::SIMPLE_MESH:
            data.vertex_data = generate_cube_vertices(config.bounding_box_size);
            data.index_data = generate_cube_indices();
            break;

        case FixtureType::COMPLEX_MESH:
            data.vertex_data = generate_sphere_vertices(config.bounding_box_size / 2, 3);
            data.index_data = generate_sphere_indices(3);
            break;

        case FixtureType::LARGE_MESH:
            data.vertex_data = generate_sphere_vertices(config.bounding_box_size / 2, 5);
            data.index_data = generate_sphere_indices(5);
            break;

        case FixtureType::BROKEN_MESH:
            data.vertex_data = generate_cube_vertices(config.bounding_box_size);
            data.index_data = generate_cube_indices();
            corrupt_data(data, config.corruption_level);
            break;

        default:
            // Default to simple mesh
            data.vertex_data = generate_cube_vertices(config.bounding_box_size);
            data.index_data = generate_cube_indices();
            break;
    }

    // Apply requested features
    if (config.include_normals) {
        // Generate normals (simplified)
        for (size_t i = 0; i < data.vertex_data.size() / 3; ++i) {
            data.vertex_data.push_back(0.0f);  // nx
            data.vertex_data.push_back(0.0f);  // ny
            data.vertex_data.push_back(1.0f);  // nz
        }
    }

    if (config.include_uv_coords) {
        // Generate UV coordinates (simplified)
        for (size_t i = 0; i < data.vertex_data.size() / 3; ++i) {
            data.vertex_data.push_back(0.5f);  // u
            data.vertex_data.push_back(0.5f);  // v
        }
    }

    if (config.include_vertex_colors) {
        // Generate vertex colors (random)
        for (size_t i = 0; i < data.vertex_data.size() / 3; ++i) {
            data.vertex_data.push_back(float_distribution_(random_generator_));  // r
            data.vertex_data.push_back(float_distribution_(random_generator_));  // g
            data.vertex_data.push_back(float_distribution_(random_generator_));  // b
        }
    }

    data.metadata.size_bytes = data.get_memory_usage();
    data.metadata.checksum = generate_checksum(data);

    log_operation("create_fixture", true);
    return data;
}

std::vector<TestData> TestDataManager::create_fixture_suite(const std::vector<FixtureConfig>& configs) {
    std::vector<TestData> fixtures;
    fixtures.reserve(configs.size());

    for (const auto& config : configs) {
        fixtures.push_back(create_fixture(config));
    }

    return fixtures;
}

TestData TestDataManager::load_test_data(const std::string& data_name) {
    // Check cache first
    auto cache_it = cache_.find(data_name);
    if (cache_it != cache_.end()) {
        return cache_it->second;
    }

    // Check memory store
    auto store_it = test_data_store_.find(data_name);
    if (store_it != test_data_store_.end()) {
        return store_it->second;
    }

    // Try to load from disk
    std::string filename = data_path_.string() + "/meshes/" + data_name + ".stl";
    if (std::filesystem::exists(filename)) {
        TestData data = import_from_stl(filename);
        if (data.is_valid()) {
            // Cache the loaded data
            if (cache_.size() < cache_size_limit_) {
                cache_[data_name] = data;
            }
            return data;
        }
    }

    LOG_WARNING("Test data not found: " + data_name);
    return TestData();
}

bool TestDataManager::save_test_data(const TestData& data, const std::string& filename) {
    try {
        std::string full_path = data_path_.string() + "/meshes/" + filename + ".stl";

        if (export_as_stl(data, full_path)) {
            test_data_store_[filename] = data;
            metadata_store_[filename] = data.metadata;
            log_operation("save_test_data", true);
            return true;
        }

        log_operation("save_test_data", false);
        return false;
    }
    catch (const std::exception& e) {
        LOG_ERROR("Failed to save test data: " + std::string(e.what()));
        return false;
    }
}

TestData TestDataManager::generate_random_mesh(const FixtureConfig& config) {
    TestData data;
    data.metadata = create_metadata("random_mesh_" + std::to_string(random_generator_()),
                                   TestDataType::MESH_DATA,
                                   "Randomly generated mesh");

    // Generate random vertices
    size_t vertex_count = config.triangle_count * 3;
    data.vertex_data.reserve(vertex_count * 3);

    for (size_t i = 0; i < vertex_count; ++i) {
        data.vertex_data.push_back(float_distribution_(random_generator_) * config.bounding_box_size);
        data.vertex_data.push_back(float_distribution_(random_generator_) * config.bounding_box_size);
        data.vertex_data.push_back(float_distribution_(random_generator_) * config.bounding_box_size);
    }

    // Generate random indices
    size_t triangle_count = config.triangle_count;
    data.index_data.reserve(triangle_count * 3);

    for (size_t i = 0; i < triangle_count; ++i) {
        uint32_t base = i * 3;
        data.index_data.push_back(base);
        data.index_data.push_back(base + 1);
        data.index_data.push_back(base + 2);
    }

    data.metadata.size_bytes = data.get_memory_usage();
    data.metadata.checksum = generate_checksum(data);

    return data;
}

TestData TestDataManager::generate_primitives(const std::string& primitive_type, size_t subdivisions) {
    TestData data;
    data.metadata = create_metadata("primitive_" + primitive_type,
                                   TestDataType::MESH_DATA,
                                   "Primitive geometry: " + primitive_type);

    if (primitive_type == "cube") {
        data.vertex_data = generate_cube_vertices(10.0f);
        data.index_data = generate_cube_indices();
    }
    else if (primitive_type == "sphere") {
        data.vertex_data = generate_sphere_vertices(5.0f, subdivisions);
        data.index_data = generate_sphere_indices(subdivisions);
    }
    else if (primitive_type == "cylinder") {
        data.vertex_data = generate_cylinder_vertices(5.0f, 10.0f, subdivisions);
        data.index_data = generate_cylinder_indices(subdivisions);
    }

    data.metadata.size_bytes = data.get_memory_usage();
    data.metadata.checksum = generate_checksum(data);

    return data;
}

TestData TestDataManager::generate_benchmark_dataset(size_t complexity_level) {
    FixtureConfig config;
    config.type = FixtureType::COMPLEX_MESH;
    config.triangle_count = complexity_level * 10000;
    config.bounding_box_size = 100.0f;

    TestData data = generate_random_mesh(config);
    data.metadata.type = TestDataType::BENCHMARK_DATA;
    data.metadata.description = "Benchmark dataset - complexity level " + std::to_string(complexity_level);
    data.metadata.tags = {"benchmark", "performance", "complexity_" + std::to_string(complexity_level)};

    return data;
}

TestData TestDataManager::generate_stress_test_data(size_t scale_factor) {
    FixtureConfig config;
    config.type = FixtureType::LARGE_MESH;
    config.triangle_count = scale_factor * 100000; // Large datasets
    config.bounding_box_size = 200.0f;

    TestData data = generate_random_mesh(config);
    data.metadata.type = TestDataType::STRESS_TEST_DATA;
    data.metadata.description = "Stress test data - scale factor " + std::to_string(scale_factor);
    data.metadata.tags = {"stress", "large", "scale_" + std::to_string(scale_factor)};

    return data;
}

bool TestDataManager::validate_test_data(const TestData& data) {
    if (!data.is_valid()) {
        return false;
    }

    // Validate checksum
    std::string calculated_checksum = generate_checksum(data);
    if (calculated_checksum != data.metadata.checksum) {
        LOG_WARNING("Data checksum mismatch for: " + data.metadata.name);
        return false;
    }

    // Validate vertex data consistency
    if (!data.vertex_data.empty() && data.vertex_data.size() % 3 != 0) {
        LOG_WARNING("Invalid vertex data size for: " + data.metadata.name);
        return false;
    }

    // Validate index data consistency
    if (!data.index_data.empty() && data.index_data.size() % 3 != 0) {
        LOG_WARNING("Invalid index data size for: " + data.metadata.name);
        return false;
    }

    return true;
}

bool TestDataManager::verify_data_integrity(const TestData& data) {
    auto validation = TestDataValidator::validate_mesh_data(data);
    return validation.is_valid;
}

bool TestDataManager::compare_with_reference(const TestData& test_data, const TestData& reference_data, float tolerance) {
    if (test_data.vertex_data.size() != reference_data.vertex_data.size()) {
        return false;
    }

    for (size_t i = 0; i < test_data.vertex_data.size(); ++i) {
        float diff = std::abs(test_data.vertex_data[i] - reference_data.vertex_data[i]);
        if (diff > tolerance) {
            return false;
        }
    }

    return true;
}

// Edge case generators

TestData TestDataManager::create_empty_dataset() {
    TestData data;
    data.metadata = create_metadata("empty_dataset", TestDataType::EDGE_CASE_DATA, "Empty dataset for edge case testing");
    data.metadata.tags = {"edge_case", "empty", "boundary"};
    return data;
}

TestData TestDataManager::create_corrupted_data(float corruption_level) {
    FixtureConfig config;
    config.type = FixtureType::BROKEN_MESH;
    config.corruption_level = corruption_level;

    TestData data = create_fixture(config);
    data.metadata.type = TestDataType::EDGE_CASE_DATA;
    data.metadata.description = "Corrupted data with corruption level " + std::to_string(corruption_level);
    data.metadata.tags = {"edge_case", "corrupted", "error_handling"};

    return data;
}

TestData TestDataManager::create_extreme_value_dataset() {
    TestData data = generate_random_mesh(FixtureConfig());

    // Add extreme values
    for (auto& value : data.vertex_data) {
        if (value > 0) {
            value = std::numeric_limits<float>::max();
        } else {
            value = std::numeric_limits<float>::lowest();
        }
    }

    data.metadata.type = TestDataType::EDGE_CASE_DATA;
    data.metadata.description = "Extreme value dataset";
    data.metadata.tags = {"edge_case", "extreme_values", "boundary"};

    return data;
}

TestData TestDataManager::create_degenerate_geometry() {
    TestData data;
    data.metadata = create_metadata("degenerate_geometry", TestDataType::EDGE_CASE_DATA, "Degenerate geometry dataset");

    // Create degenerate triangles (zero area)
    data.vertex_data = {
        0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 0.0f
    };

    data.index_data = {0, 1, 2, 3, 4, 5};
    data.metadata.tags = {"edge_case", "degenerate", "zero_area"};

    return data;
}

// Configuration data generators

TestData TestDataManager::create_printer_profile(const std::string& printer_type) {
    TestData data;
    data.metadata = create_metadata("printer_profile_" + printer_type, TestDataType::CONFIGURATION_DATA, "Printer profile for " + printer_type);

    std::string profile_json;
    if (printer_type == "bambu_a1") {
        profile_json = R"({
            "name": "Bambu Lab A1",
            "bed_size": [256, 256],
            "max_height": 256,
            "nozzle_diameter": 0.4,
            "extruder_count": 1,
            "max_speed": 500,
            "supports_retraction": true,
            "has_heated_bed": true
        })";
    }
    else if (printer_type == "ender_3") {
        profile_json = R"({
            "name": "Creality Ender 3",
            "bed_size": [220, 220],
            "max_height": 250,
            "nozzle_diameter": 0.4,
            "extruder_count": 1,
            "max_speed": 200,
            "supports_retraction": true,
            "has_heated_bed": true
        })";
    }

    data.text_data = profile_json;
    data.metadata.file_format = "json";
    data.metadata.tags = {"config", "printer", printer_type};

    return data;
}

TestData TestDataManager::create_material_profile(const std::string& material_type) {
    TestData data;
    data.metadata = create_metadata("material_profile_" + material_type, TestDataType::CONFIGURATION_DATA, "Material profile for " + material_type);

    std::string profile_json;
    if (material_type == "pla") {
        profile_json = R"({
            "name": "PLA",
            "type": "PLA",
            "extruder_temp": 200,
            "bed_temp": 60,
            "filament_diameter": 1.75,
            "density": 1.24,
            "color": "#FF0000"
        })";
    }
    else if (material_type == "abs") {
        profile_json = R"({
            "name": "ABS",
            "type": "ABS",
            "extruder_temp": 240,
            "bed_temp": 110,
            "filament_diameter": 1.75,
            "density": 1.04,
            "color": "#0000FF"
        })";
    }

    data.text_data = profile_json;
    data.metadata.file_format = "json";
    data.metadata.tags = {"config", "material", material_type};

    return data;
}

// G-code test data generators

TestData TestDataManager::create_gcode_sample(const std::string& pattern_type) {
    TestData data;
    data.metadata = create_metadata("gcode_sample_" + pattern_type, TestDataType::GCODE_DATA, "G-code sample: " + pattern_type);

    std::string gcode;
    if (pattern_type == "calibration") {
        gcode = "; Calibration pattern\nG28 ; Home all axes\nG1 Z5 F3000\nG1 X10 Y10 Z0.2 F1500\nG1 X100 Y10 E10 F600\nG1 X100 Y100 E10 F600\nG1 X10 Y100 E10 F600\nG1 X10 Y10 E10 F600";
    }
    else if (pattern_type == "benchy") {
        gcode = "; Benchy start\nG28\nG1 Z5\nG1 X100 Y100 Z0.2\nM104 S200\nM140 S60\n; Benchy body would follow...\n";
    }

    data.text_data = gcode;
    data.metadata.file_format = "gcode";
    data.metadata.tags = {"gcode", "sample", pattern_type};

    return data;
}

// Private helper methods

std::string TestDataManager::generate_checksum(const TestData& data) {
    std::hash<std::string> hasher;
    std::string combined;

    combined += data.metadata.name;
    combined += std::to_string(data.vertex_data.size());
    combined += std::to_string(data.index_data.size());
    combined += std::to_string(data.binary_data.size());
    combined += data.text_data;

    return std::to_string(hasher(combined));
}

TestDataMetadata TestDataManager::create_metadata(const std::string& name, TestDataType type, const std::string& description) {
    TestDataMetadata metadata;
    metadata.name = name;
    metadata.description = description;
    metadata.type = type;
    metadata.created_date = std::chrono::system_clock::now();
    metadata.is_reference = false;
    return metadata;
}

// Mesh generation helpers

std::vector<float> TestDataManager::generate_cube_vertices(float size) {
    float half_size = size / 2.0f;
    return {
        // Front face
        -half_size, -half_size,  half_size,
         half_size, -half_size,  half_size,
         half_size,  half_size,  half_size,
        -half_size,  half_size,  half_size,
        // Back face
        -half_size, -half_size, -half_size,
        -half_size,  half_size, -half_size,
         half_size,  half_size, -half_size,
         half_size, -half_size, -half_size,
    };
}

std::vector<uint32_t> TestDataManager::generate_cube_indices() {
    return {
        0, 1, 2, 0, 2, 3,    // Front
        4, 5, 6, 4, 6, 7,    // Back
        0, 4, 7, 0, 7, 1,    // Bottom
        2, 6, 5, 2, 5, 3,    // Top
        0, 3, 5, 0, 5, 4,    // Left
        1, 7, 6, 1, 6, 2     // Right
    };
}

std::vector<float> TestDataManager::generate_sphere_vertices(float radius, size_t subdivisions) {
    std::vector<float> vertices;

    // Generate vertices using spherical coordinates
    for (size_t i = 0; i <= subdivisions; ++i) {
        float theta = (float)i / subdivisions * M_PI;
        float sin_theta = std::sin(theta);
        float cos_theta = std::cos(theta);

        for (size_t j = 0; j <= subdivisions; ++j) {
            float phi = (float)j / subdivisions * 2 * M_PI;
            float sin_phi = std::sin(phi);
            float cos_phi = std::cos(phi);

            float x = radius * sin_theta * cos_phi;
            float y = radius * sin_theta * sin_phi;
            float z = radius * cos_theta;

            vertices.push_back(x);
            vertices.push_back(y);
            vertices.push_back(z);
        }
    }

    return vertices;
}

std::vector<uint32_t> TestDataManager::generate_sphere_indices(size_t subdivisions) {
    std::vector<uint32_t> indices;

    for (size_t i = 0; i < subdivisions; ++i) {
        for (size_t j = 0; j < subdivisions; ++j) {
            uint32_t current = i * (subdivisions + 1) + j;
            uint32_t next = current + subdivisions + 1;

            // First triangle
            indices.push_back(current);
            indices.push_back(next);
            indices.push_back(current + 1);

            // Second triangle
            indices.push_back(next);
            indices.push_back(next + 1);
            indices.push_back(current + 1);
        }
    }

    return indices;
}

std::vector<float> TestDataManager::generate_cylinder_vertices(float radius, float height, size_t segments) {
    std::vector<float> vertices;

    // Center points for top and bottom
    vertices.push_back(0.0f); vertices.push_back(0.0f); vertices.push_back(0.0f);    // Bottom center
    vertices.push_back(0.0f); vertices.push_back(0.0f); vertices.push_back(height);  // Top center

    // Generate circle vertices
    for (size_t i = 0; i <= segments; ++i) {
        float angle = (float)i / segments * 2 * M_PI;
        float x = radius * std::cos(angle);
        float y = radius * std::sin(angle);

        // Bottom circle
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(0.0f);

        // Top circle
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(height);
    }

    return vertices;
}

std::vector<uint32_t> TestDataManager::generate_cylinder_indices(size_t segments) {
    std::vector<uint32_t> indices;

    // Bottom triangles
    for (size_t i = 0; i < segments; ++i) {
        indices.push_back(0);  // Bottom center
        indices.push_back(2 + i * 2);
        indices.push_back(2 + ((i + 1) % segments) * 2);
    }

    // Top triangles
    for (size_t i = 0; i < segments; ++i) {
        indices.push_back(1);  // Top center
        indices.push_back(3 + ((i + 1) % segments) * 2);
        indices.push_back(3 + i * 2);
    }

    // Side triangles
    for (size_t i = 0; i < segments; ++i) {
        uint32_t current_bottom = 2 + i * 2;
        uint32_t current_top = 3 + i * 2;
        uint32_t next_bottom = 2 + ((i + 1) % segments) * 2;
        uint32_t next_top = 3 + ((i + 1) % segments) * 2;

        // First side triangle
        indices.push_back(current_bottom);
        indices.push_back(current_top);
        indices.push_back(next_bottom);

        // Second side triangle
        indices.push_back(current_top);
        indices.push_back(next_top);
        indices.push_back(next_bottom);
    }

    return indices;
}

void TestDataManager::corrupt_data(TestData& data, float corruption_level) {
    if (corruption_level <= 0.0f) return;

    // Corrupt vertex data
    if (!data.vertex_data.empty()) {
        add_noise(data.vertex_data, corruption_level * 0.1f);
    }

    // Randomly remove some indices
    if (!data.index_data.empty() && corruption_level > 0.5f) {
        std::vector<uint8_t> index_bytes;
        index_bytes.insert(index_bytes.end(),
                          reinterpret_cast<const uint8_t*>(data.index_data.data()),
                          reinterpret_cast<const uint8_t*>(data.index_data.data() + data.index_data.size()));

        remove_random_elements(index_bytes, corruption_level * 0.2f);

        data.index_data.resize(index_bytes.size() / sizeof(uint32_t));
        std::memcpy(data.index_data.data(), index_bytes.data(), index_bytes.size());
    }
}

void TestDataManager::add_noise(std::vector<float>& data, float noise_level) {
    std::normal_distribution<float> noise(0.0f, noise_level);

    for (auto& value : data) {
        value += noise(random_generator_);
    }
}

void TestDataManager::remove_random_elements(std::vector<uint8_t>& data, float removal_rate) {
    size_t elements_to_remove = static_cast<size_t>(data.size() * removal_rate);

    for (size_t i = 0; i < elements_to_remove && !data.empty(); ++i) {
        size_t index = random_generator_() % data.size();
        data.erase(data.begin() + index);
    }
}

// File I/O methods

bool TestDataManager::export_as_stl(const TestData& data, const std::string& filename) {
    try {
        std::ofstream file(filename, std::ios::binary);
        if (!file) return false;

        // STL header
        std::string header = "TurboSnail Test Data STL";
        file.write(header.c_str(), std::min(header.size(), size_t(80)));
        file.seekp(80);

        // Pad header to 80 bytes
        if (header.size() < 80) {
            std::string padding(80 - header.size(), '\0');
            file.write(padding.c_str(), padding.size());
        }

        // Triangle count
        uint32_t triangle_count = data.index_data.size() / 3;
        file.write(reinterpret_cast<const char*>(&triangle_count), sizeof(uint32_t));

        // Triangle data
        for (size_t i = 0; i < triangle_count; ++i) {
            // Normal (simplified)
            float normal[3] = {0.0f, 0.0f, 1.0f};
            file.write(reinterpret_cast<const char*>(normal), sizeof(normal));

            // Vertices
            for (int j = 0; j < 3; ++j) {
                uint32_t index = data.index_data[i * 3 + j] * 3;
                if (index + 2 < data.vertex_data.size()) {
                    float vertex[3] = {
                        data.vertex_data[index],
                        data.vertex_data[index + 1],
                        data.vertex_data[index + 2]
                    };
                    file.write(reinterpret_cast<const char*>(vertex), sizeof(vertex));
                }
            }

            // Attribute byte count
            uint16_t attribute_count = 0;
            file.write(reinterpret_cast<const char*>(&attribute_count), sizeof(uint16_t));
        }

        return true;
    }
    catch (const std::exception& e) {
        LOG_ERROR("Failed to export STL: " + std::string(e.what()));
        return false;
    }
}

TestData TestDataManager::import_from_stl(const std::string& filename) {
    TestData data;
    data.metadata = create_metadata("imported_stl", TestDataType::MESH_DATA, "Imported from STL file");

    try {
        std::ifstream file(filename, std::ios::binary);
        if (!file) return data;

        // Read header
        char header[80];
        file.read(header, 80);

        // Read triangle count
        uint32_t triangle_count;
        file.read(reinterpret_cast<char*>(&triangle_count), sizeof(uint32_t));

        // Read triangle data
        data.vertex_data.reserve(triangle_count * 9); // 3 vertices × 3 coordinates
        data.index_data.reserve(triangle_count * 3);

        for (uint32_t i = 0; i < triangle_count; ++i) {
            // Skip normal
            file.seekg(12, std::ios::cur);

            // Read 3 vertices
            for (int j = 0; j < 3; ++j) {
                float vertex[3];
                file.read(reinterpret_cast<char*>(vertex), sizeof(vertex));

                data.vertex_data.push_back(vertex[0]);
                data.vertex_data.push_back(vertex[1]);
                data.vertex_data.push_back(vertex[2]);
            }

            // Skip attribute byte count
            file.seekg(2, std::ios::cur);

            // Add indices
            data.index_data.push_back(i * 3);
            data.index_data.push_back(i * 3 + 1);
            data.index_data.push_back(i * 3 + 2);
        }

        data.metadata.size_bytes = data.get_memory_usage();
        data.metadata.checksum = generate_checksum(data);
        data.metadata.file_format = "stl";

        return data;
    }
    catch (const std::exception& e) {
        LOG_ERROR("Failed to import STL: " + std::string(e.what()));
        return TestData();
    }
}

void TestDataManager::ensure_directory_exists(const std::filesystem::path& path) {
    if (!std::filesystem::exists(path)) {
        std::filesystem::create_directories(path);
    }
}

void TestDataManager::log_operation(const std::string& operation, bool success) {
    if (success) {
        LOG_DEBUG("TestDataManager operation succeeded: " + operation);
    } else {
        LOG_WARNING("TestDataManager operation failed: " + operation);
    }
}

void TestDataManager::track_performance(const std::string& operation) {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_operation_time_);

    if (elapsed.count() > 1000) { // Log slow operations
        LOG_INFO("TestDataManager performance: " + operation + " took " + std::to_string(elapsed.count()) + "ms");
    }

    last_operation_time_ = now;
}

// TestFixtureBuilder Implementation

TestFixtureBuilder::TestFixtureBuilder(TestDataManager& manager) : data_manager_(manager) {}

TestData TestFixtureBuilder::build_benchy_fixture() {
    return load_or_create_fixture("benchy", [this]() {
        FixtureConfig config;
        config.type = FixtureType::COMPLEX_MESH;
        config.triangle_count = 25000; // Typical Benchy complexity
        config.bounding_box_size = 60.0f;

        TestData data = data_manager_.generate_random_mesh(config);
        data.metadata.name = "benchy_standard";
        data.metadata.description = "Standard 3D Benchy test model";
        data.metadata.tags = {"benchmark", "standard", "benchy"};

        return data;
    });
}

TestData TestFixtureBuilder::build_calibration_fixture() {
    return load_or_create_fixture("calibration", [this]() {
        FixtureConfig config;
        config.type = FixtureType::SIMPLE_MESH;
        config.triangle_count = 1000;
        config.bounding_box_size = 20.0f;

        TestData data = data_manager_.create_fixture(config);
        data.metadata.name = "calibration_cube";
        data.metadata.description = "Calibration cube for testing";
        data.metadata.tags = {"calibration", "simple", "cube"};

        return data;
    });
}

TestData TestFixtureBuilder::build_small_performance_fixture() {
    return load_or_create_fixture("perf_small", [this]() {
        return data_manager_.generate_benchmark_dataset(1);
    });
}

TestData TestFixtureBuilder::build_medium_performance_fixture() {
    return load_or_create_fixture("perf_medium", [this]() {
        return data_manager_.generate_benchmark_dataset(5);
    });
}

TestData TestFixtureBuilder::build_large_performance_fixture() {
    return load_or_create_fixture("perf_large", [this]() {
        return data_manager_.generate_benchmark_dataset(50);
    });
}

TestData TestFixtureBuilder::build_huge_performance_fixture() {
    return load_or_create_fixture("perf_huge", [this]() {
        return data_manager_.generate_benchmark_dataset(100);
    });
}

TestData TestFixtureBuilder::build_non_manifold_fixture() {
    return load_or_create_fixture("non_manifold", [this]() {
        TestData data = data_manager_.create_empty_dataset();
        data.vertex_data = {
            0.0f, 0.0f, 0.0f,
            1.0f, 0.0f, 0.0f,
            0.5f, 1.0f, 0.0f,
            0.5f, -1.0f, 0.0f
        };
        data.index_data = {0, 1, 2, 0, 1, 3}; // Non-manifold edge

        data.metadata.name = "non_manifold_test";
        data.metadata.description = "Non-manifold geometry for error testing";
        data.metadata.tags = {"error_handling", "non_manifold", "edge_case"};

        return data;
    });
}

std::vector<TestData> TestFixtureBuilder::build_comprehensive_benchmark_suite() {
    return {
        build_small_performance_fixture(),
        build_medium_performance_fixture(),
        build_large_performance_fixture(),
        build_huge_performance_fixture(),
        build_benchy_fixture(),
        build_calibration_fixture()
    };
}

std::vector<TestData> TestFixtureBuilder::build_regression_test_suite() {
    return {
        build_non_manifold_fixture(),
        data_manager_.create_corrupted_data(0.5f),
        data_manager_.create_degenerate_geometry(),
        data_manager_.create_extreme_value_dataset()
    };
}

std::vector<TestData> TestFixtureBuilder::build_validation_suite() {
    return {
        build_calibration_fixture(),
        build_benchy_fixture(),
        data_manager_.generate_primitives("cube", 1),
        data_manager_.generate_primitives("sphere", 2),
        data_manager_.generate_primitives("cylinder", 8)
    };
}

TestData TestFixtureBuilder::load_or_create_fixture(const std::string& name, std::function<TestData()> creator) {
    TestData existing = data_manager_.load_test_data(name);
    if (existing.is_valid()) {
        return existing;
    }

    TestData new_data = creator();
    data_manager_.save_test_data(new_data, name);
    return new_data;
}

// TestDataValidator Implementation

TestDataValidator::ValidationResult TestDataValidator::validate_mesh_data(const TestData& data) {
    ValidationResult result;

    if (data.vertex_data.empty()) {
        result.is_valid = false;
        result.errors.push_back("Empty vertex data");
        return result;
    }

    if (data.vertex_data.size() % 3 != 0) {
        result.is_valid = false;
        result.errors.push_back("Vertex data size not divisible by 3");
    }

    if (!data.index_data.empty() && data.index_data.size() % 3 != 0) {
        result.is_valid = false;
        result.errors.push_back("Index data size not divisible by 3");
    }

    // Check for degenerate faces
    if (!data.vertex_data.empty() && !data.index_data.empty()) {
        auto degenerate_count = count_degenerate_faces(data.vertex_data, data.index_data);
        if (degenerate_count > 0) {
            result.warnings.push_back("Found " + std::to_string(degenerate_count) + " degenerate faces");
        }
    }

    // Calculate mesh metrics
    result.metrics = calculate_mesh_metrics(data.vertex_data, data.index_data);

    return result;
}

TestDataValidator::ValidationResult TestDataValidator::validate_configuration_data(const TestData& data) {
    ValidationResult result;

    if (data.text_data.empty()) {
        result.is_valid = false;
        result.errors.push_back("Empty configuration data");
        return result;
    }

    // Basic JSON validation
    if (data.text_data.front() != '{' || data.text_data.back() != '}') {
        result.warnings.push_back("Configuration data may not be valid JSON");
    }

    result.is_valid = true;
    return result;
}

TestDataValidator::ValidationResult TestDataValidator::validate_gcode_data(const TestData& data) {
    ValidationResult result;

    if (data.text_data.empty()) {
        result.is_valid = false;
        result.errors.push_back("Empty G-code data");
        return result;
    }

    // Check for basic G-code structure
    bool has_gcode_commands = false;
    std::istringstream stream(data.text_data);
    std::string line;

    while (std::getline(stream, line)) {
        if (!line.empty() && (line[0] == 'G' || line[0] == 'M' || line[0] == 'T')) {
            has_gcode_commands = true;
            break;
        }
    }

    if (!has_gcode_commands) {
        result.warnings.push_back("No G-code commands found");
    }

    result.is_valid = true;
    return result;
}

TestDataValidator::ValidationResult TestDataValidator::validate_reference_data(const TestData& data) {
    ValidationResult result = validate_mesh_data(data); // Basic mesh validation

    if (!data.metadata.is_reference) {
        result.warnings.push_back("Data not marked as reference data");
    }

    return result;
}

bool TestDataValidator::check_manifold_property(const std::vector<float>& vertices, const std::vector<uint32_t>& indices) {
    // Simplified manifold check - ensure each edge appears exactly twice
    std::map<std::pair<uint32_t, uint32_t>, int> edge_count;

    for (size_t i = 0; i < indices.size(); i += 3) {
        uint32_t v1 = indices[i];
        uint32_t v2 = indices[i + 1];
        uint32_t v3 = indices[i + 2];

        // Ensure edges are ordered consistently
        auto add_edge = [&edge_count](uint32_t a, uint32_t b) {
            if (a > b) std::swap(a, b);
            edge_count[{a, b}]++;
        };

        add_edge(v1, v2);
        add_edge(v2, v3);
        add_edge(v3, v1);
    }

    // Check that all edges appear exactly twice (manifold)
    for (const auto& [edge, count] : edge_count) {
        if (count != 2) {
            return false;
        }
    }

    return true;
}

bool TestDataValidator::check_water_tightness(const std::vector<float>& vertices, const std::vector<uint32_t>& indices) {
    // Water-tightness implies manifold property
    return check_manifold_property(vertices, indices);
}

size_t TestDataValidator::count_degenerate_faces(const std::vector<float>& vertices, const std::vector<uint32_t>& indices) {
    size_t degenerate_count = 0;

    for (size_t i = 0; i < indices.size(); i += 3) {
        uint32_t i1 = indices[i] * 3;
        uint32_t i2 = indices[i + 1] * 3;
        uint32_t i3 = indices[i + 2] * 3;

        if (i1 + 2 >= vertices.size() || i2 + 2 >= vertices.size() || i3 + 2 >= vertices.size()) {
            degenerate_count++;
            continue;
        }

        // Check if all vertices are the same (zero area triangle)
        if (vertices[i1] == vertices[i2] && vertices[i1] == vertices[i3] &&
            vertices[i1 + 1] == vertices[i2 + 1] && vertices[i1 + 1] == vertices[i3 + 1] &&
            vertices[i1 + 2] == vertices[i2 + 2] && vertices[i1 + 2] == vertices[i3 + 2]) {
            degenerate_count++;
        }
    }

    return degenerate_count;
}

std::unordered_map<std::string, float> TestDataValidator::calculate_mesh_metrics(const std::vector<float>& vertices, const std::vector<uint32_t>& indices) {
    std::unordered_map<std::string, float> metrics;

    if (vertices.empty()) {
        return metrics;
    }

    metrics["vertex_count"] = static_cast<float>(vertices.size() / 3);
    metrics["triangle_count"] = static_cast<float>(indices.size() / 3);

    // Calculate bounding box
    float min_x = vertices[0], max_x = vertices[0];
    float min_y = vertices[1], max_y = vertices[1];
    float min_z = vertices[2], max_z = vertices[2];

    for (size_t i = 3; i < vertices.size(); i += 3) {
        min_x = std::min(min_x, vertices[i]);
        max_x = std::max(max_x, vertices[i]);
        min_y = std::min(min_y, vertices[i + 1]);
        max_y = std::max(max_y, vertices[i + 1]);
        min_z = std::min(min_z, vertices[i + 2]);
        max_z = std::max(max_z, vertices[i + 2]);
    }

    metrics["bounding_box_volume"] = (max_x - min_x) * (max_y - min_y) * (max_z - min_z);
    metrics["bounding_box_x"] = max_x - min_x;
    metrics["bounding_box_y"] = max_y - min_y;
    metrics["bounding_box_z"] = max_z - min_z;

    if (!indices.empty()) {
        metrics["surface_area"] = calculate_surface_area(vertices, indices);
        metrics["volume"] = calculate_mesh_volume(vertices, indices);
        metrics["boundary_edges"] = static_cast<float>(count_boundary_edges(indices));
    }

    return metrics;
}

float TestDataValidator::calculate_surface_area(const std::vector<float>& vertices, const std::vector<uint32_t>& indices) {
    float total_area = 0.0f;

    for (size_t i = 0; i < indices.size(); i += 3) {
        uint32_t i1 = indices[i] * 3;
        uint32_t i2 = indices[i + 1] * 3;
        uint32_t i3 = indices[i + 2] * 3;

        if (i1 + 2 >= vertices.size() || i2 + 2 >= vertices.size() || i3 + 2 >= vertices.size()) {
            continue;
        }

        // Calculate triangle area using cross product
        float v1x = vertices[i2] - vertices[i1];
        float v1y = vertices[i2 + 1] - vertices[i1 + 1];
        float v1z = vertices[i2 + 2] - vertices[i1 + 2];

        float v2x = vertices[i3] - vertices[i1];
        float v2y = vertices[i3 + 1] - vertices[i1 + 1];
        float v2z = vertices[i3 + 2] - vertices[i1 + 2];

        float cross_x = v1y * v2z - v1z * v2y;
        float cross_y = v1z * v2x - v1x * v2z;
        float cross_z = v1x * v2y - v1y * v2x;

        float area = 0.5f * std::sqrt(cross_x * cross_x + cross_y * cross_y + cross_z * cross_z);
        total_area += area;
    }

    return total_area;
}

float TestDataValidator::calculate_mesh_volume(const std::vector<float>& vertices, const std::vector<uint32_t>& indices) {
    float volume = 0.0f;

    for (size_t i = 0; i < indices.size(); i += 3) {
        uint32_t i1 = indices[i] * 3;
        uint32_t i2 = indices[i + 1] * 3;
        uint32_t i3 = indices[i + 2] * 3;

        if (i1 + 2 >= vertices.size() || i2 + 2 >= vertices.size() || i3 + 2 >= vertices.size()) {
            continue;
        }

        // Calculate signed tetrahedron volume
        float v1x = vertices[i1];
        float v1y = vertices[i1 + 1];
        float v1z = vertices[i1 + 2];

        float v2x = vertices[i2];
        float v2y = vertices[i2 + 1];
        float v2z = vertices[i2 + 2];

        float v3x = vertices[i3];
        float v3y = vertices[i3 + 1];
        float v3z = vertices[i3 + 2];

        volume += (v1x * (v2y * v3z - v3y * v2z) +
                  v2x * (v3y * v1z - v1y * v3z) +
                  v3x * (v1y * v2z - v2y * v1z)) / 6.0f;
    }

    return std::abs(volume);
}

size_t TestDataValidator::count_boundary_edges(const std::vector<uint32_t>& indices) {
    std::map<std::pair<uint32_t, uint32_t>, int> edge_count;

    for (size_t i = 0; i < indices.size(); i += 3) {
        uint32_t v1 = indices[i];
        uint32_t v2 = indices[i + 1];
        uint32_t v3 = indices[i + 2];

        auto add_edge = [&edge_count](uint32_t a, uint32_t b) {
            if (a > b) std::swap(a, b);
            edge_count[{a, b}]++;
        };

        add_edge(v1, v2);
        add_edge(v2, v3);
        add_edge(v3, v1);
    }

    size_t boundary_count = 0;
    for (const auto& [edge, count] : edge_count) {
        if (count == 1) {
            boundary_count++;
        }
    }

    return boundary_count;
}

// Convenience functions

namespace test_data {

TestData create_standard_test_mesh() {
    TestDataManager& manager = TestDataManager::get_instance();
    TestFixtureBuilder builder(manager);
    return builder.build_calibration_fixture();
}

TestData create_performance_test_mesh(size_t complexity) {
    TestDataManager& manager = TestDataManager::get_instance();
    return manager.generate_benchmark_dataset(complexity);
}

TestData create_error_test_mesh(const std::string& error_type) {
    TestDataManager& manager = TestDataManager::get_instance();

    if (error_type == "non_manifold") {
        TestFixtureBuilder builder(manager);
        return builder.build_non_manifold_fixture();
    }
    else if (error_type == "corrupted") {
        return manager.create_corrupted_data(0.5f);
    }
    else if (error_type == "degenerate") {
        return manager.create_degenerate_geometry();
    }

    return TestData();
}

std::vector<TestData> create_comprehensive_test_suite() {
    TestDataManager& manager = TestDataManager::get_instance();
    TestFixtureBuilder builder(manager);

    return {
        builder.build_small_performance_fixture(),
        builder.build_medium_performance_fixture(),
        builder.build_large_performance_fixture(),
        builder.build_calibration_fixture(),
        builder.build_benchy_fixture(),
        builder.build_non_manifold_fixture()
    };
}

bool setup_test_environment() {
    TestDataManager& manager = TestDataManager::get_instance();
    return manager.initialize();
}

bool cleanup_test_environment() {
    TestDataManager& manager = TestDataManager::get_instance();
    return manager.cleanup();
}

bool validate_test_data_integrity() {
    TestDataManager& manager = TestDataManager::get_instance();
    return manager.validate_integrity();
}

TestData get_reference_data(const std::string& test_name) {
    TestDataManager& manager = TestDataManager::get_instance();
    return manager.load_test_data("reference_" + test_name);
}

void register_test_data_usage(const std::string& data_name) {
    // This could be expanded to track usage statistics
    LOG_DEBUG("Test data used: " + data_name);
}

std::string generate_test_report() {
    TestDataManager& manager = TestDataManager::get_instance();
    return manager.generate_data_report();
}

} // namespace test_data

} // namespace testing
} // namespace turbo_snail