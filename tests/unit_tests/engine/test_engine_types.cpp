/**
 * @file test_engine_types.cpp
 * @brief Unit tests for engine types and data structures
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "engine/types.hpp"

using namespace turbo_snail::testing;

class EngineTypesTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("engine_types_test");
    }

    void TearDown() override {
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
};

// Test Point2D type
TURBOSNAIL_TEST_F(EngineTypesTest, Point2D_BasicOperations) {
    engine::Point2D p1{1.0, 2.0};
    engine::Point2D p2{3.0, 4.0};

    // Test basic properties
    EXPECT_NEAR(p1.x, 1.0, 1e-6);
    EXPECT_NEAR(p1.y, 2.0, 1e-6);

    // Test arithmetic operations
    auto sum = p1 + p2;
    EXPECT_NEAR(sum.x, 4.0, 1e-6);
    EXPECT_NEAR(sum.y, 6.0, 1e-6);

    auto diff = p2 - p1;
    EXPECT_NEAR(diff.x, 2.0, 1e-6);
    EXPECT_NEAR(diff.y, 2.0, 1e-6);

    auto scaled = p1 * 2.0;
    EXPECT_NEAR(scaled.x, 2.0, 1e-6);
    EXPECT_NEAR(scaled.y, 4.0, 1e-6);

    // Test distance calculation
    double distance = p1.distance_to(p2);
    EXPECT_NEAR(distance, std::sqrt(8.0), 1e-6);

    // Test magnitude
    double magnitude = p1.magnitude();
    EXPECT_NEAR(magnitude, std::sqrt(5.0), 1e-6);

    // Test normalization
    auto normalized = p1.normalized();
    EXPECT_NEAR(normalized.magnitude(), 1.0, 1e-6);
}

// Test LineSegment2D type
TURBOSNAIL_TEST_F(EngineTypesTest, LineSegment2D_BasicOperations) {
    engine::Point2D start{0.0, 0.0};
    engine::Point2D end{3.0, 4.0};
    engine::LineSegment2D segment{start, end};

    // Test basic properties
    EXPECT_NEAR(segment.length(), 5.0, 1e-6);
    EXPECT_NEAR(segment.midpoint().x, 1.5, 1e-6);
    EXPECT_NEAR(segment.midpoint().y, 2.0, 1e-6);

    // Test direction vector
    auto direction = segment.direction();
    EXPECT_NEAR(direction.x, 0.6, 1e-6); // 3/5
    EXPECT_NEAR(direction.y, 0.8, 1e-6); // 4/5

    // Test point on line
    EXPECT_TRUE(segment.contains_point(engine::Point2D{1.5, 2.0}, 1e-6));
    EXPECT_FALSE(segment.contains_point(engine::Point2D{5.0, 5.0}, 1e-6));

    // Test line intersection
    engine::LineSegment2D other{{0.0, 3.0}, {3.0, 0.0}};
    auto intersection = segment.intersects(other);
    EXPECT_TRUE(intersection.has_value());
    EXPECT_NEAR(intersection->x, 1.8, 1e-6);
    EXPECT_NEAR(intersection->y, 2.4, 1e-6);
}

// Test Polygon2D type
TURBOSNAIL_TEST_F(EngineTypesTest, Polygon2D_BasicOperations) {
    // Create a simple triangle
    std::vector<engine::Point2D> vertices = {
        {0.0, 0.0},
        {1.0, 0.0},
        {0.5, 1.0}
    };
    engine::Polygon2D triangle{vertices};

    // Test basic properties
    EXPECT_EQ(triangle.vertex_count(), 3);
    EXPECT_NEAR(triangle.area(), 0.5, 1e-6);
    EXPECT_NEAR(triangle.perimeter(), 1.0 + 1.0 + std::sqrt(0.5), 1e-6);

    // Test point containment
    EXPECT_TRUE(triangle.contains_point(engine::Point2D{0.5, 0.5}));
    EXPECT_FALSE(triangle.contains_point(engine::Point2D{2.0, 2.0}));

    // Test centroid
    auto centroid = triangle.centroid();
    EXPECT_NEAR(centroid.x, 0.5, 1e-6);
    EXPECT_NEAR(centroid.y, 1.0/3.0, 1e-6);

    // Test bounding box
    auto bbox = triangle.bounding_box();
    EXPECT_NEAR(bbox.min.x, 0.0, 1e-6);
    EXPECT_NEAR(bbox.min.y, 0.0, 1e-6);
    EXPECT_NEAR(bbox.max.x, 1.0, 1e-6);
    EXPECT_NEAR(bbox.max.y, 1.0, 1e-6);

    // Test polygon validation
    EXPECT_TRUE(triangle.is_valid());
    EXPECT_TRUE(triangle.is_simple());
    EXPECT_TRUE(triangle.is_convex());

    // Test degenerate polygon
    std::vector<engine::Point2D> degenerate_vertices = {{0.0, 0.0}, {0.0, 0.0}, {0.0, 0.0}};
    engine::Polygon2D degenerate{degenerate_vertices};
    EXPECT_FALSE(degenerate.is_valid());
}

// Test Path2D type
TURBOSNAIL_TEST_F(EngineTypesTest, Path2D_BasicOperations) {
    std::vector<engine::Point2D> points = {
        {0.0, 0.0},
        {1.0, 0.0},
        {1.0, 1.0},
        {0.0, 1.0}
    };
    engine::Path2D path{points};

    // Test basic properties
    EXPECT_EQ(path.point_count(), 4);
    EXPECT_NEAR(path.length(), 3.0, 1e-6);

    // Test path operations
    auto reversed = path.reversed();
    EXPECT_EQ(reversed.point_count(), 4);
    EXPECT_NEAR(reversed.length(), 3.0, 1e-6);

    // Test path simplification
    auto simplified = path.simplified(1e-3);
    EXPECT_LE(simplified.point_count(), path.point_count());

    // Test path interpolation
    auto interpolated = path.interpolate(0.5); // Middle of path
    EXPECT_NEAR(interpolated.x, 1.0, 1e-6);
    EXPECT_NEAR(interpolated.y, 0.5, 1e-6);

    // Test path smoothing
    auto smoothed = path.smoothed(0.1);
    EXPECT_GE(smoothed.point_count(), path.point_count());
}

// Test Layer type
TURBOSNAIL_TEST_F(EngineTypesTest, Layer_BasicOperations) {
    engine::Layer layer;
    layer.z_height = 0.2;
    layer.thickness = 0.2;
    layer.layer_index = 0;

    // Test basic properties
    EXPECT_NEAR(layer.z_height, 0.2, 1e-6);
    EXPECT_NEAR(layer.thickness, 0.2, 1e-6);
    EXPECT_EQ(layer.layer_index, 0);
    EXPECT_TRUE(layer.polygons.empty());
    EXPECT_TRUE(layer.is_valid());

    // Add polygons to layer
    std::vector<engine::Point2D> vertices = {{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}};
    engine::Polygon2D square{vertices};
    layer.polygons.push_back(square);

    EXPECT_EQ(layer.polygon_count(), 1);
    EXPECT_NEAR(layer.total_area(), 1.0, 1e-6);

    // Test layer statistics
    auto stats = layer.get_statistics();
    EXPECT_EQ(stats.polygon_count, 1);
    EXPECT_NEAR(stats.total_area, 1.0, 1e-6);
    EXPECT_GT(stats.perimeter_length, 0.0);

    // Test layer operations
    layer.set_type(engine::LayerType::PERIMETER);
    EXPECT_EQ(layer.get_type(), engine::LayerType::PERIMETER);

    layer.set_material("PLA");
    EXPECT_EQ(layer.get_material(), "PLA");
}

// Test SlicingParameters type
TURBOSNAIL_TEST_F(EngineTypesTest, SlicingParameters_BasicOperations) {
    engine::SlicingParameters params;

    // Test default values
    EXPECT_NEAR(params.layer_height, 0.2, 1e-6);
    EXPECT_NEAR(params.first_layer_height, 0.2, 1e-6);
    EXPECT_NEAR(params.nozzle_diameter, 0.4, 1e-6);
    EXPECT_NEAR(params.filament_diameter, 1.75, 1e-6);
    EXPECT_NEAR(params.extrusion_width, 0.4, 1e-6);
    EXPECT_NEAR(params.print_speed, 50.0, 1e-6);

    // Test parameter validation
    EXPECT_TRUE(params.is_valid());

    // Test invalid parameters
    params.layer_height = 0.0;
    EXPECT_FALSE(params.is_valid());
}

// Test LayerStack type
TURBOSNAIL_TEST_F(EngineTypesTest, LayerStack_BasicOperations) {
    engine::LayerStack stack;

    // Test empty stack
    EXPECT_TRUE(stack.empty());
    EXPECT_EQ(stack.layer_count(), 0);
    EXPECT_NEAR(stack.total_height(), 0.0, 1e-6);

    // Add layers
    for (int i = 0; i < 10; ++i) {
        engine::Layer layer;
        layer.z_height = i * 0.2;
        layer.thickness = 0.2;
        layer.layer_index = i;
        stack.add_layer(layer);
    }

    EXPECT_FALSE(stack.empty());
    EXPECT_EQ(stack.layer_count(), 10);
    EXPECT_NEAR(stack.total_height(), 1.8, 1e-6); // 9 layers * 0.2mm

    // Test layer access
    auto first_layer = stack.get_layer(0);
    EXPECT_TRUE(first_layer.has_value());
    EXPECT_NEAR(first_layer->z_height, 0.0, 1e-6);

    auto last_layer = stack.get_layer(9);
    EXPECT_TRUE(last_layer.has_value());
    EXPECT_NEAR(last_layer->z_height, 1.8, 1e-6);

    // Test invalid layer access
    auto invalid_layer = stack.get_layer(10);
    EXPECT_FALSE(invalid_layer.has_value());

    // Test layer stack statistics
    auto stats = stack.get_statistics();
    EXPECT_EQ(stats.total_layers, 10);
    EXPECT_NEAR(stats.total_height, 1.8, 1e-6);
    EXPECT_NEAR(stats.average_layer_height, 0.2, 1e-6);
}

// Test Toolpath type
TURBOSNAIL_TEST_F(EngineTypesTest, Toolpath_BasicOperations) {
    engine::Toolpath toolpath;

    // Test empty toolpath
    EXPECT_TRUE(toolpath.empty());
    EXPECT_EQ(toolpath.point_count(), 0);
    EXPECT_NEAR(toolpath.total_length(), 0.0, 1e-6);

    // Add points to toolpath
    toolpath.add_point({0.0, 0.0, 0.0});
    toolpath.add_point({1.0, 0.0, 0.0});
    toolpath.add_point({1.0, 1.0, 0.0});
    toolpath.add_point({0.0, 1.0, 0.0});

    EXPECT_FALSE(toolpath.empty());
    EXPECT_EQ(toolpath.point_count(), 4);
    EXPECT_NEAR(toolpath.total_length(), 3.0, 1e-6);

    // Test toolpath properties
    toolpath.set_type(engine::ToolpathType::EXTERNAL_PERIMETER);
    EXPECT_EQ(toolpath.get_type(), engine::ToolpathType::EXTERNAL_PERIMETER);

    toolpath.set_extrusion_rate(1.0);
    EXPECT_NEAR(toolpath.get_extrusion_rate(), 1.0, 1e-6);

    toolpath.set_print_speed(50.0);
    EXPECT_NEAR(toolpath.get_print_speed(), 50.0, 1e-6);

    // Test toolpath operations
    auto simplified = toolpath.simplify(1e-3);
    EXPECT_LE(simplified.point_count(), toolpath.point_count());

    auto optimized = toolpath.optimize_path();
    EXPECT_TRUE(optimized.is_valid());
}

// Test SliceResult type
TURBOSNAIL_TEST_F(EngineTypesTest, SliceResult_BasicOperations) {
    engine::SliceResult result;

    // Test empty result
    EXPECT_TRUE(result.layers.empty());
    EXPECT_EQ(result.total_layers, 0);
    EXPECT_NEAR(result.min_z, 0.0, 1e-6);
    EXPECT_NEAR(result.max_z, 0.0, 1e-6);
    EXPECT_TRUE(result.is_valid());

    // Add layers
    for (int i = 0; i < 5; ++i) {
        engine::Layer layer;
        layer.z_height = i * 0.2;
        layer.thickness = 0.2;
        layer.layer_index = i;
        result.layers.push_back(layer);
    }

    result.total_layers = 5;
    result.min_z = 0.0;
    result.max_z = 0.8;

    EXPECT_EQ(result.layers.size(), 5);
    EXPECT_EQ(result.total_layers, 5);
    EXPECT_NEAR(result.min_z, 0.0, 1e-6);
    EXPECT_NEAR(result.max_z, 0.8, 1e-6);

    // Test result validation
    EXPECT_TRUE(result.is_valid());

    // Test slicing statistics
    auto stats = result.get_statistics();
    EXPECT_EQ(stats.layer_count, 5);
    EXPECT_NEAR(stats.total_height, 0.8, 1e-6);
    EXPECT_NEAR(stats.average_layer_height, 0.2, 1e-6);
}

// Test PerformanceMetrics type
TURBOSNAIL_TEST_F(EngineTypesTest, PerformanceMetrics_BasicOperations) {
    engine::PerformanceMetrics metrics;

    // Test initial state
    EXPECT_EQ(metrics.operation_count, 0);
    EXPECT_NEAR(metrics.total_time_ms, 0.0, 1e-6);
    EXPECT_NEAR(metrics.average_time_ms, 0.0, 1e-6);
    EXPECT_NEAR(metrics.min_time_ms, std::numeric_limits<double>::max(), 1e-6);
    EXPECT_NEAR(metrics.max_time_ms, 0.0, 1e-6);

    // Add measurements
    metrics.add_measurement(10.0);
    metrics.add_measurement(20.0);
    metrics.add_measurement(15.0);

    EXPECT_EQ(metrics.operation_count, 3);
    EXPECT_NEAR(metrics.total_time_ms, 45.0, 1e-6);
    EXPECT_NEAR(metrics.average_time_ms, 15.0, 1e-6);
    EXPECT_NEAR(metrics.min_time_ms, 10.0, 1e-6);
    EXPECT_NEAR(metrics.max_time_ms, 20.0, 1e-6);

    // Test statistics calculation
    EXPECT_NEAR(metrics.standard_deviation(), 5.0, 1e-6);
    EXPECT_NEAR(metrics.median_time_ms, 15.0, 1e-6);

    // Test metrics reset
    metrics.reset();
    EXPECT_EQ(metrics.operation_count, 0);
    EXPECT_NEAR(metrics.total_time_ms, 0.0, 1e-6);
}

// Test Memory usage
TURBOSNAIL_TEST_F(EngineTypesTest, Types_MemoryUsage) {
    // Check that types have reasonable memory footprint
    EXPECT_EQ(sizeof(engine::Point2D), 2 * sizeof(double));
    EXPECT_EQ(sizeof(engine::LineSegment2D), 2 * sizeof(engine::Point2D));
    EXPECT_EQ(sizeof(engine::Polygon2D), sizeof(std::vector<engine::Point2D>));
    EXPECT_EQ(sizeof(engine::Layer), sizeof(std::vector<engine::Polygon2D>) + 3 * sizeof(double) + sizeof(int));

    // Test alignment
    EXPECT_EQ(alignof(engine::Point2D), alignof(double));
    EXPECT_EQ(alignof(engine::LineSegment2D), alignof(engine::Point2D));
}

// Test Serialization
TURBOSNAIL_TEST_F(EngineTypesTest, Types_Serialization) {
    // Test Point2D serialization
    engine::Point2D point{1.0, 2.0};
    auto point_json = point.to_json();
    EXPECT_EQ(point_json["x"], 1.0);
    EXPECT_EQ(point_json["y"], 2.0);

    auto point_from_json = engine::Point2D::from_json(point_json);
    EXPECT_NEAR(point_from_json.x, point.x, 1e-6);
    EXPECT_NEAR(point_from_json.y, point.y, 1e-6);

    // Test Polygon2D serialization
    std::vector<engine::Point2D> vertices = {{0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}};
    engine::Polygon2D triangle{vertices};

    auto polygon_json = triangle.to_json();
    EXPECT_TRUE(polygon_json.is_array());
    EXPECT_EQ(polygon_json.size(), 3);

    auto polygon_from_json = engine::Polygon2D::from_json(polygon_json);
    EXPECT_EQ(polygon_from_json.vertex_count(), triangle.vertex_count());

    // Test Layer serialization
    engine::Layer layer;
    layer.z_height = 0.2;
    layer.thickness = 0.2;
    layer.layer_index = 0;

    auto layer_json = layer.to_json();
    EXPECT_EQ(layer_json["z_height"], 0.2);
    EXPECT_EQ(layer_json["thickness"], 0.2);
    EXPECT_EQ(layer_json["layer_index"], 0);

    auto layer_from_json = engine::Layer::from_json(layer_json);
    EXPECT_NEAR(layer_from_json.z_height, layer.z_height, 1e-6);
    EXPECT_NEAR(layer_from_json.thickness, layer.thickness, 1e-6);
    EXPECT_EQ(layer_from_json.layer_index, layer.layer_index);
}

// Test Performance of geometric operations
TURBOSNAIL_PERFORMANCE_TEST_F(EngineTypesTest, Point2DOperationsPerformance, 10.0) {
    std::vector<engine::Point2D> points(1000);
    for (auto& p : points) {
        p = {1.0, 2.0};
    }

    PerformanceTimer timer;

    // Perform many point operations
    for (size_t i = 0; i < points.size() - 1; ++i) {
        auto sum = points[i] + points[i + 1];
        auto distance = points[i].distance_to(points[i + 1]);
        auto magnitude = points[i].magnitude();
        auto normalized = points[i].normalized();
    }

    double elapsed = timer.elapsed_ms();
    TURBOSNAIL_ASSERT_PERFORMANCE_LE("Point2DOperationsPerformance", elapsed, 10.0);
}

TURBOSNAIL_PERFORMANCE_TEST_F(EngineTypesTest, PolygonOperationsPerformance, 50.0) {
    // Create a complex polygon
    std::vector<engine::Point2D> vertices;
    for (int i = 0; i < 100; ++i) {
        double angle = 2.0 * M_PI * i / 100.0;
        vertices.push_back({std::cos(angle), std::sin(angle)});
    }
    engine::Polygon2D circle{vertices};

    PerformanceTimer timer;

    // Perform polygon operations
    auto area = circle.area();
    auto centroid = circle.centroid();
    auto bbox = circle.bounding_box();
    auto is_valid = circle.is_valid();
    auto is_convex = circle.is_convex();

    double elapsed = timer.elapsed_ms();
    TURBOSNAIL_ASSERT_PERFORMANCE_LE("PolygonOperationsPerformance", elapsed, 50.0);
}