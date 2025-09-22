/**
 * @file test_input_types.cpp
 * @brief Unit tests for input types and data structures
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "mesh_generator.hpp"
#include "gcode_validator.hpp"
#include "input/types.hpp"

using namespace turbo_snail::testing;

class InputTypesTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("types_test");
    }

    void TearDown() override {
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
};

// Test basic vector3 type operations
TURBOSNAIL_TEST_F(InputTypesTest, Vector3_BasicOperations) {
    io::Vector3 v1{1.0, 2.0, 3.0};
    io::Vector3 v2{4.0, 5.0, 6.0};

    // Test addition
    io::Vector3 sum = v1 + v2;
    EXPECT_NEAR(sum.x, 5.0, 1e-6);
    EXPECT_NEAR(sum.y, 7.0, 1e-6);
    EXPECT_NEAR(sum.z, 9.0, 1e-6);

    // Test subtraction
    io::Vector3 diff = v2 - v1;
    EXPECT_NEAR(diff.x, 3.0, 1e-6);
    EXPECT_NEAR(diff.y, 3.0, 1e-6);
    EXPECT_NEAR(diff.z, 3.0, 1e-6);

    // Test scalar multiplication
    io::Vector3 scaled = v1 * 2.0;
    EXPECT_NEAR(scaled.x, 2.0, 1e-6);
    EXPECT_NEAR(scaled.y, 4.0, 1e-6);
    EXPECT_NEAR(scaled.z, 6.0, 1e-6);

    // Test magnitude
    double magnitude = v1.magnitude();
    EXPECT_NEAR(magnitude, std::sqrt(1.0 + 4.0 + 9.0), 1e-6);

    // Test normalization
    io::Vector3 normalized = v1.normalized();
    EXPECT_NEAR(normalized.magnitude(), 1.0, 1e-6);
}

// Test vector3 utility functions
TURBOSNAIL_TEST_F(InputTypesTest, Vector3_UtilityFunctions) {
    io::Vector3 v{1.0, 0.0, 0.0};
    io::Vector3 v2{0.0, 1.0, 0.0};

    // Test dot product
    double dot = v.dot(v2);
    EXPECT_NEAR(dot, 0.0, 1e-6);

    // Test cross product
    io::Vector3 cross = v.cross(v2);
    EXPECT_NEAR(cross.x, 0.0, 1e-6);
    EXPECT_NEAR(cross.y, 0.0, 1e-6);
    EXPECT_NEAR(cross.z, 1.0, 1e-6);

    // Test distance
    io::Vector3 v3{3.0, 4.0, 0.0};
    double distance = v.distance_to(v3);
    EXPECT_NEAR(distance, 5.0, 1e-6);

    // Test angle
    double angle = v.angle_to(v3);
    EXPECT_NEAR(angle, std::acos(3.0 / 5.0), 1e-6);
}

// Test BoundingBox type
TURBOSNAIL_TEST_F(InputTypesTest, BoundingBox_BasicOperations) {
    io::Vector3 min{0.0, 0.0, 0.0};
    io::Vector3 max{10.0, 10.0, 10.0};
    io::BoundingBox bbox{min, max};

    // Test dimensions
    io::Vector3 size = bbox.size();
    EXPECT_NEAR(size.x, 10.0, 1e-6);
    EXPECT_NEAR(size.y, 10.0, 1e-6);
    EXPECT_NEAR(size.z, 10.0, 1e-6);

    // Test center
    io::Vector3 center = bbox.center();
    EXPECT_NEAR(center.x, 5.0, 1e-6);
    EXPECT_NEAR(center.y, 5.0, 1e-6);
    EXPECT_NEAR(center.z, 5.0, 1e-6);

    // Test volume
    double volume = bbox.volume();
    EXPECT_NEAR(volume, 1000.0, 1e-6);

    // Test contains point
    io::Vector3 inside{5.0, 5.0, 5.0};
    io::Vector3 outside{15.0, 5.0, 5.0};
    EXPECT_TRUE(bbox.contains(inside));
    EXPECT_FALSE(bbox.contains(outside));

    // Test expand
    bbox.expand(io::Vector3{15.0, 15.0, 15.0});
    EXPECT_NEAR(bbox.max.x, 15.0, 1e-6);
    EXPECT_NEAR(bbox.max.y, 15.0, 1e-6);
    EXPECT_NEAR(bbox.max.z, 15.0, 1e-6);
}

// Test Triangle type
TURBOSNAIL_TEST_F(InputTypesTest, Triangle_BasicOperations) {
    io::Vector3 v1{0.0, 0.0, 0.0};
    io::Vector3 v2{1.0, 0.0, 0.0};
    io::Vector3 v3{0.0, 1.0, 0.0};
    io::Triangle triangle{v1, v2, v3};

    // Test normal calculation
    io::Vector3 normal = triangle.normal();
    EXPECT_NEAR(normal.x, 0.0, 1e-6);
    EXPECT_NEAR(normal.y, 0.0, 1e-6);
    EXPECT_NEAR(normal.z, 1.0, 1e-6);

    // Test area calculation
    double area = triangle.area();
    EXPECT_NEAR(area, 0.5, 1e-6);

    // Test center calculation
    io::Vector3 center = triangle.center();
    EXPECT_NEAR(center.x, 1.0/3.0, 1e-6);
    EXPECT_NEAR(center.y, 1.0/3.0, 1e-6);
    EXPECT_NEAR(center.z, 0.0, 1e-6);

    // Test contains point (2D projection)
    io::Vector3 inside{0.25, 0.25, 0.0};
    io::Vector3 outside{1.0, 1.0, 0.0};
    EXPECT_TRUE(triangle.contains_point_2d(inside));
    EXPECT_FALSE(triangle.contains_point_2d(outside));
}

// Test Color type
TURBOSNAIL_TEST_F(InputTypesTest, Color_BasicOperations) {
    io::Color color{255, 128, 64, 255};

    // Test component access
    EXPECT_EQ(color.r, 255);
    EXPECT_EQ(color.g, 128);
    EXPECT_EQ(color.b, 64);
    EXPECT_EQ(color.a, 255);

    // Test normalization
    io::Color normalized = color.normalized();
    EXPECT_NEAR(normalized.r, 1.0, 1e-3);
    EXPECT_NEAR(normalized.g, 128.0/255.0, 1e-3);
    EXPECT_NEAR(normalized.b, 64.0/255.0, 1e-3);
    EXPECT_NEAR(normalized.a, 1.0, 1e-3);

    // Test linear interpolation
    io::Color other{0, 0, 0, 255};
    io::Color lerp = io::Color::lerp(color, other, 0.5);
    EXPECT_EQ(lerp.r, 128);
    EXPECT_EQ(lerp.g, 64);
    EXPECT_EQ(lerp.b, 32);
    EXPECT_EQ(lerp.a, 255);

    // Test hex conversion
    uint32_t hex = color.to_hex();
    EXPECT_EQ(hex, 0xFF8040FF);

    io::Color from_hex = io::Color::from_hex(0xFF8040FF);
    EXPECT_EQ(from_hex.r, 255);
    EXPECT_EQ(from_hex.g, 128);
    EXPECT_EQ(from_hex.b, 64);
    EXPECT_EQ(from_hex.a, 255);
}

// Test Transform type
TURBOSNAIL_TEST_F(InputTypesTest, Transform_BasicOperations) {
    io::Transform transform;

    // Test translation
    transform.translation = {1.0, 2.0, 3.0};
    transform.scale = {2.0, 2.0, 2.0};
    transform.rotation = {0.0, 0.0, M_PI/2.0}; // 90 degrees around Z

    io::Vector3 point{1.0, 0.0, 0.0};
    io::Vector3 transformed = transform.apply(point);

    // After 90-degree rotation around Z and scaling by 2, (1,0,0) should become (0,2,0) + translation
    EXPECT_NEAR(transformed.x, 1.0, 1e-6);  // translation.x
    EXPECT_NEAR(transformed.y, 4.0, 1e-6);  // translation.y + 2
    EXPECT_NEAR(transformed.z, 3.0, 1e-6);  // translation.z

    // Test matrix conversion
    auto matrix = transform.to_matrix();
    EXPECT_EQ(matrix.size(), 16); // 4x4 matrix

    // Test inverse
    auto inverse = transform.inverse();
    io::Vector3 restored = inverse.apply(transformed);
    EXPECT_NEAR(restored.x, point.x, 1e-6);
    EXPECT_NEAR(restored.y, point.y, 1e-6);
    EXPECT_NEAR(restored.z, point.z, 1e-6);
}

// Test MaterialProperties type
TURBOSNAIL_TEST_F(InputTypesTest, MaterialProperties_BasicOperations) {
    io::MaterialProperties material;

    // Test basic properties
    material.name = "PLA";
    material.density = 1.24; // g/cm³
    material.filament_diameter = 1.75; // mm
    material.nozzle_diameter = 0.4; // mm
    material.extrusion_multiplier = 1.0;

    EXPECT_EQ(material.name, "PLA");
    EXPECT_NEAR(material.density, 1.24, 1e-6);
    EXPECT_NEAR(material.filament_diameter, 1.75, 1e-6);
    EXPECT_NEAR(material.nozzle_diameter, 0.4, 1e-6);
    EXPECT_NEAR(material.extrusion_multiplier, 1.0, 1e-6);

    // Test temperature ranges
    material.nozzle_temperature_range = {180.0, 220.0};
    material.bed_temperature_range = {50.0, 70.0};

    EXPECT_EQ(material.nozzle_temperature_range.min, 180.0);
    EXPECT_EQ(material.nozzle_temperature_range.max, 220.0);
    EXPECT_EQ(material.bed_temperature_range.min, 50.0);
    EXPECT_EQ(material.bed_temperature_range.max, 70.0);

    // Test validation
    EXPECT_TRUE(material.is_valid());

    // Test invalid material
    io::MaterialProperties invalid;
    invalid.name = "";
    EXPECT_FALSE(invalid.is_valid());
}

// Test ModelInfo type
TURBOSNAIL_TEST_F(InputTypesTest, ModelInfo_BasicOperations) {
    io::ModelInfo info;

    // Test basic properties
    info.filename = "test.stl";
    info.format = io::FileFormat::STL;
    info.triangle_count = 12;
    info.vertex_count = 8;
    info.file_size = 1024;

    EXPECT_EQ(info.filename, "test.stl");
    EXPECT_EQ(info.format, io::FileFormat::STL);
    EXPECT_EQ(info.triangle_count, 12);
    EXPECT_EQ(info.vertex_count, 8);
    EXPECT_EQ(info.file_size, 1024);

    // Test bounding box
    info.bounding_box = io::BoundingBox{{-5.0, -5.0, -5.0}, {5.0, 5.0, 5.0}};
    EXPECT_NEAR(info.bounding_box.volume(), 1000.0, 1e-6);

    // Test validation
    EXPECT_TRUE(info.is_valid());

    // Test invalid info
    io::ModelInfo invalid;
    invalid.filename = "";
    EXPECT_FALSE(invalid.is_valid());
}

// Test Serialization
TURBOSNAIL_TEST_F(InputTypesTest, Types_Serialization) {
    // Test Vector3 serialization
    io::Vector3 v{1.0, 2.0, 3.0};
    auto v_json = v.to_json();
    EXPECT_EQ(v_json["x"], 1.0);
    EXPECT_EQ(v_json["y"], 2.0);
    EXPECT_EQ(v_json["z"], 3.0);

    io::Vector3 v_from_json = io::Vector3::from_json(v_json);
    EXPECT_NEAR(v_from_json.x, v.x, 1e-6);
    EXPECT_NEAR(v_from_json.y, v.y, 1e-6);
    EXPECT_NEAR(v_from_json.z, v.z, 1e-6);

    // Test Color serialization
    io::Color color{255, 128, 64, 255};
    auto c_json = color.to_json();
    EXPECT_EQ(c_json["r"], 255);
    EXPECT_EQ(c_json["g"], 128);
    EXPECT_EQ(c_json["b"], 64);
    EXPECT_EQ(c_json["a"], 255);

    io::Color c_from_json = io::Color::from_json(c_json);
    EXPECT_EQ(c_from_json.r, color.r);
    EXPECT_EQ(c_from_json.g, color.g);
    EXPECT_EQ(c_from_json.b, color.b);
    EXPECT_EQ(c_from_json.a, color.a);

    // Test BoundingBox serialization
    io::BoundingBox bbox{{0.0, 0.0, 0.0}, {10.0, 10.0, 10.0}};
    auto b_json = bbox.to_json();
    EXPECT_EQ(b_json["min"]["x"], 0.0);
    EXPECT_EQ(b_json["max"]["x"], 10.0);

    io::BoundingBox b_from_json = io::BoundingBox::from_json(b_json);
    EXPECT_NEAR(b_from_json.min.x, bbox.min.x, 1e-6);
    EXPECT_NEAR(b_from_json.max.x, bbox.max.x, 1e-6);
}

// Test Type Validation
TURBOSNAIL_TEST_F(InputTypesTest, Types_Validation) {
    // Test Vector3 validation
    io::Vector3 valid_vec{1.0, 2.0, 3.0};
    io::Vector3 invalid_vec{std::numeric_limits<double>::infinity(), 2.0, 3.0};

    EXPECT_TRUE(valid_vec.is_valid());
    EXPECT_FALSE(invalid_vec.is_valid());

    // Test Color validation
    io::Color valid_color{255, 128, 64, 255};
    io::Color invalid_color{300, -50, 64, 300};

    EXPECT_TRUE(valid_color.is_valid());
    EXPECT_FALSE(invalid_color.is_valid());

    // Test BoundingBox validation
    io::BoundingBox valid_bbox{{0.0, 0.0, 0.0}, {10.0, 10.0, 10.0}};
    io::BoundingBox invalid_bbox{{10.0, 10.0, 10.0}, {0.0, 0.0, 0.0}}; // invalid min > max

    EXPECT_TRUE(valid_bbox.is_valid());
    EXPECT_FALSE(invalid_bbox.is_valid());
}

// Test Performance of Type Operations
TURBOSNAIL_PERFORMANCE_TEST_F(InputTypesTest, Vector3OperationsPerformance, 10.0) {
    std::vector<io::Vector3> vectors(1000);
    for (auto& v : vectors) {
        v = {1.0, 2.0, 3.0};
    }

    PerformanceTimer timer;

    // Perform many vector operations
    for (size_t i = 0; i < vectors.size() - 1; ++i) {
        auto sum = vectors[i] + vectors[i + 1];
        auto dot = vectors[i].dot(vectors[i + 1]);
        auto cross = vectors[i].cross(vectors[i + 1]);
    }

    double elapsed = timer.elapsed_ms();
    TURBOSNAIL_ASSERT_PERFORMANCE_LE("Vector3OperationsPerformance", elapsed, 10.0);
}

// Test Memory Usage
TURBOSNAIL_TEST_F(InputTypesTest, Types_MemoryUsage) {
    // Check that types have reasonable memory footprint
    EXPECT_EQ(sizeof(io::Vector3), 3 * sizeof(double));
    EXPECT_EQ(sizeof(io::Color), 4 * sizeof(uint8_t));
    EXPECT_EQ(sizeof(io::Triangle), 3 * sizeof(io::Vector3));
    EXPECT_EQ(sizeof(io::BoundingBox), 2 * sizeof(io::Vector3));

    // Test alignment
    EXPECT_EQ(alignof(io::Vector3), alignof(double));
    EXPECT_EQ(alignof(io::Color), alignof(uint8_t));
}