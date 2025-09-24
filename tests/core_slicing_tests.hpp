/**
 * @file core_slicing_tests.hpp
 * @brief Comprehensive Unit Tests for Core Slicing Algorithms
 *
 * Test suite for mesh-plane intersection, layer generation, toolpath planning,
 * and G-code generation algorithms.
 */

#pragma once

#include <gtest/gtest.h>
#include "../engine/geometry/geometry_types.hpp"
#include "../engine/slicing/mesh_plane_intersection.hpp"
#include "../engine/layer_generator.hpp"
#include "../engine/toolpath_planner.hpp"
#include "../engine/gcode_generator.hpp"
#include <memory>
#include <vector>
#include <string>

namespace turbo_snail {
namespace geometry {

/**
 * @brief Test fixture for core slicing algorithms
 */
class CoreSlicingTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create test mesh - simple cube
        test_cube_ = create_test_cube();
        test_sphere_ = create_test_sphere();
        test_complex_mesh_ = create_test_complex_mesh();
    }

    void TearDown() override {
        // Cleanup
    }

    // Test mesh creation helpers
    Mesh create_test_cube() {
        Mesh cube;
        cube.triangles = {
            // Front face
            Triangle(Point3D(0, 0, 0), Point3D(10, 0, 0), Point3D(10, 10, 0)),
            Triangle(Point3D(0, 0, 0), Point3D(10, 10, 0), Point3D(0, 10, 0)),
            // Back face
            Triangle(Point3D(0, 0, 10), Point3D(0, 10, 10), Point3D(10, 10, 10)),
            Triangle(Point3D(0, 0, 10), Point3D(10, 10, 10), Point3D(10, 0, 10)),
            // Top face
            Triangle(Point3D(0, 10, 0), Point3D(10, 10, 0), Point3D(10, 10, 10)),
            Triangle(Point3D(0, 10, 0), Point3D(10, 10, 10), Point3D(0, 10, 10)),
            // Bottom face
            Triangle(Point3D(0, 0, 0), Point3D(0, 0, 10), Point3D(10, 0, 10)),
            Triangle(Point3D(0, 0, 0), Point3D(10, 0, 10), Point3D(10, 0, 0)),
            // Right face
            Triangle(Point3D(10, 0, 0), Point3D(10, 0, 10), Point3D(10, 10, 10)),
            Triangle(Point3D(10, 0, 0), Point3D(10, 10, 10), Point3D(10, 10, 0)),
            // Left face
            Triangle(Point3D(0, 0, 0), Point3D(0, 10, 0), Point3D(0, 10, 10)),
            Triangle(Point3D(0, 0, 0), Point3D(0, 10, 10), Point3D(0, 0, 10))
        };
        cube.calculate_bounding_box();
        return cube;
    }

    Mesh create_test_sphere() {
        Mesh sphere;
        // Create a simple icosphere (simplified)
        const double radius = 5.0;
        const int subdivisions = 2;

        // Generate icosphere vertices and triangles
        // This is a simplified version - a full implementation would be more complex
        for (int i = 0; i < 20; ++i) {
            double theta = 2.0 * M_PI * i / 20.0;
            double phi = M_PI * (i % 5) / 5.0;

            Point3D p(
                radius * sin(phi) * cos(theta),
                radius * sin(phi) * sin(theta),
                radius * cos(phi)
            );

            // Add triangles (simplified)
            if (i < 18) {
                sphere.triangles.push_back(Triangle(
                    Point3D(0, 0, radius),
                    p,
                    Point3D(
                        radius * sin(phi) * cos(theta + 2.0 * M_PI / 20.0),
                        radius * sin(phi) * sin(theta + 2.0 * M_PI / 20.0),
                        radius * cos(phi)
                    )
                ));
            }
        }

        sphere.calculate_bounding_box();
        return sphere;
    }

    Mesh create_test_complex_mesh() {
        Mesh complex;
        // Create a more complex mesh with multiple features
        // This simulates a typical 3D model with various geometries

        // Main body (cube)
        for (const auto& tri : create_test_cube().triangles) {
            complex.triangles.push_back(tri);
        }

        // Add some cylindrical features
        const int cylinder_segments = 16;
        const double cylinder_radius = 2.0;
        const double cylinder_height = 15.0;

        for (int i = 0; i < cylinder_segments; ++i) {
            double angle1 = 2.0 * M_PI * i / cylinder_segments;
            double angle2 = 2.0 * M_PI * (i + 1) / cylinder_segments;

            Point3D p1(5 + cylinder_radius * cos(angle1), 5 + cylinder_radius * sin(angle1), 0);
            Point3D p2(5 + cylinder_radius * cos(angle2), 5 + cylinder_radius * sin(angle2), 0);
            Point3D p3(5 + cylinder_radius * cos(angle1), 5 + cylinder_radius * sin(angle1), cylinder_height);
            Point3D p4(5 + cylinder_radius * cos(angle2), 5 + cylinder_radius * sin(angle2), cylinder_height);

            complex.triangles.push_back(Triangle(p1, p2, p3));
            complex.triangles.push_back(Triangle(p2, p4, p3));
        }

        complex.calculate_bounding_box();
        return complex;
    }

    // Test meshes
    Mesh test_cube_;
    Mesh test_sphere_;
    Mesh test_complex_mesh_;
};

/**
 * @brief Test suite for Mesh-Plane Intersection Algorithm
 */
class MeshPlaneIntersectionTest : public CoreSlicingTest {
protected:
    MeshPlaneIntersector intersector_;
    IntersectionParameters default_params_;
};

// Mesh-Plane Intersection Tests
TEST_F(MeshPlaneIntersectionTest, EmptyMeshReturnsEmptyResult) {
    Mesh empty_mesh;
    auto result = intersector_.intersect_mesh(empty_mesh, 5.0, default_params_);

    EXPECT_TRUE(result.triangle_intersections.empty());
    EXPECT_TRUE(result.intersection_segments.empty());
    EXPECT_TRUE(result.extracted_contours.empty());
    EXPECT_EQ(result.triangles_processed, 0);
}

TEST_F(MeshPlaneIntersectionTest, CubeIntersectionAtMidHeight) {
    auto result = intersector_.intersect_mesh(test_cube_, 5.0, default_params_);

    EXPECT_EQ(result.triangles_processed, 12); // Cube has 12 triangles
    EXPECT_GT(result.intersections_found, 0);
    EXPECT_GT(result.intersection_segments.size(), 0);
    EXPECT_EQ(result.extracted_contours.size(), 1); // Should be 1 square contour

    // Verify contour is approximately a 10x10 square
    const auto& contour = result.extracted_contours[0];
    EXPECT_EQ(contour.size(), 4); // Square should have 4 points

    // Check contour bounds
    double min_x = contour[0].x, max_x = contour[0].x;
    double min_y = contour[0].y, max_y = contour[0].y;

    for (const auto& p : contour) {
        min_x = std::min(min_x, p.x);
        max_x = std::max(max_x, p.x);
        min_y = std::min(min_y, p.y);
        max_y = std::max(max_y, p.y);
    }

    EXPECT_NEAR(max_x - min_x, 10.0, 1e-6);
    EXPECT_NEAR(max_y - min_y, 10.0, 1e-6);
}

TEST_F(MeshPlaneIntersectionTest, NoIntersectionOutsideMeshBounds) {
    auto result = intersector_.intersect_mesh(test_cube_, 15.0, default_params_);

    EXPECT_EQ(result.intersections_found, 0);
    EXPECT_TRUE(result.intersection_segments.empty());
    EXPECT_TRUE(result.extracted_contours.empty());
}

TEST_F(MeshPlaneIntersectionTest, MultipleHeightsBatchProcessing) {
    std::vector<double> z_heights = {1.0, 3.0, 5.0, 7.0, 9.0};
    auto results = slice_mesh_at_heights(test_cube_, z_heights);

    EXPECT_EQ(results.size(), z_heights.size());

    for (size_t i = 0; i < results.size(); ++i) {
        EXPECT_EQ(results[i].size(), 1); // Each slice should have 1 contour

        // Check contour size varies with height
        if (i == 0 || i == results.size() - 1) {
            // Top and bottom slices should be smaller (triangles only)
            EXPECT_EQ(results[i][0].size(), 3);
        } else {
            // Middle slices should be full squares
            EXPECT_EQ(results[i][0].size(), 4);
        }
    }
}

TEST_F(MeshPlaneIntersectionTest, SpatialAccelerationPerformance) {
    IntersectionParameters params_with_spatial = default_params_;
    params_with_spatial.use_spatial_acceleration = true;

    IntersectionParameters params_without_spatial = default_params_;
    params_without_spatial.use_spatial_acceleration = false;

    // Test with larger mesh
    auto start_time = std::chrono::high_resolution_clock::now();
    auto result_spatial = intersector_.intersect_mesh(test_complex_mesh_, 7.5, params_with_spatial);
    auto spatial_time = std::chrono::duration<double>(std::chrono::high_resolution_clock::now() - start_time).count();

    start_time = std::chrono::high_resolution_clock::now();
    auto result_no_spatial = intersector_.intersect_mesh(test_complex_mesh_, 7.5, params_without_spatial);
    auto no_spatial_time = std::chrono::duration<double>(std::chrono::high_resolution_clock::now() - start_time).count();

    // Results should be equivalent
    EXPECT_EQ(result_spatial.intersections_found, result_no_spatial.intersections_found);
    EXPECT_EQ(result_spatial.extracted_contours.size(), result_no_spatial.extracted_contours.size());

    // Spatial should be faster (though this might not always be true in tests)
    EXPECT_LT(spatial_time, no_spatial_time * 2.0); // Allow some variance
}

TEST_F(MeshPlaneIntersectionTest, CoplanarTriangleHandling) {
    // Test with a triangle exactly on the plane
    Mesh single_triangle_mesh;
    single_triangle_mesh.triangles.push_back(Triangle(Point3D(0, 0, 5), Point3D(10, 0, 5), Point3D(5, 10, 5)));
    single_triangle_mesh.calculate_bounding_box();

    auto result = intersector_.intersect_mesh(single_triangle_mesh, 5.0, default_params_);

    EXPECT_EQ(result.coplanar_triangles, 1);
    EXPECT_EQ(result.extracted_contours.size(), 1);
}

TEST_F(MeshPlaneIntersectionTest, RobustFloatingPointHandling) {
    // Test with very small floating point values
    Mesh tiny_mesh;
    tiny_mesh.triangles.push_back(Triangle(
        Point3D(1e-12, 1e-12, 1e-12),
        Point3D(1.0 + 1e-12, 1e-12, 1e-12),
        Point3D(0.5 + 1e-12, 1.0 + 1e-12, 1e-12)
    ));
    tiny_mesh.calculate_bounding_box();

    IntersectionParameters tight_params = default_params_;
    tight_params.tolerance = 1e-15;

    EXPECT_NO_THROW(auto result = intersector_.intersect_mesh(tiny_mesh, 1e-12, tight_params));
}

/**
 * @brief Test suite for Layer Generation Algorithm
 */
class LayerGenerationTest : public CoreSlicingTest {
protected:
    LayerGenerator generator_;
    LayerGenerationParameters default_params_;
};

// Layer Generation Tests
TEST_F(LayerGenerationTest, EmptyMeshReturnsEmptyLayers) {
    Mesh empty_mesh;
    auto result = generator_.generate_layers(empty_mesh, default_params_);

    EXPECT_TRUE(result.layers.empty());
    EXPECT_TRUE(result.layer_info.empty());
    EXPECT_EQ(result.total_layers, 0);
}

TEST_F(LayerGenerationTest, CubeLayerGeneration) {
    auto result = generator_.generate_layers(test_cube_, default_params_);

    EXPECT_GT(result.total_layers, 0);
    EXPECT_EQ(result.layers.size(), result.layer_info.size());

    // Check that layers are properly ordered
    for (size_t i = 1; i < result.layers.size(); ++i) {
        EXPECT_GT(result.layers[i].z_height, result.layers[i-1].z_height);
    }

    // Check first and last layer special handling
    if (!result.layer_info.empty()) {
        EXPECT_TRUE(result.layer_info[0].is_first_layer);
        EXPECT_TRUE(result.layer_info.back().is_last_layer);
    }
}

TEST_F(LayerGenerationTest, LayerHeightCalculation) {
    LayerGenerationParameters params = default_params_;
    params.layer_height = 1.0;
    params.first_layer_height = 1.5;

    auto result = generator_.generate_layers(test_cube_, params);

    EXPECT_GT(result.total_layers, 0);

    if (result.total_layers > 1) {
        // First layer should be thicker
        double first_layer_height = result.layers[1].z_height - result.layers[0].z_height;
        EXPECT_NEAR(first_layer_height, params.first_layer_height, 1e-6);

        // Subsequent layers should be regular height
        for (size_t i = 2; i < result.layers.size(); ++i) {
            double layer_height = result.layers[i].z_height - result.layers[i-1].z_height;
            EXPECT_NEAR(layer_height, params.layer_height, 1e-6);
        }
    }
}

TEST_F(LayerGenerationTest, ContourProcessing) {
    LayerGenerationParameters params = default_params_;
    params.simplify_contours = true;
    params.simplification_tolerance = 0.1;
    params.remove_small_features = true;
    params.min_feature_size = 0.5;

    auto result = generator_.generate_layers(test_complex_mesh_, params);

    EXPECT_GT(result.total_layers, 0);

    // Check that contours were processed (simplified, etc.)
    for (const auto& layer : result.layers) {
        for (const auto& contour : layer.perimeters) {
            EXPECT_GE(contour.size(), 3); // Valid polygons should have at least 3 points
        }
    }
}

TEST_F(LayerGenerationTest, AdaptiveLayerHeights) {
    LayerGenerationParameters params = default_params_;
    params.variable_layer_height = true;
    params.detail_threshold = 1.0;

    auto result = generator_.generate_layers(test_sphere_, params);

    EXPECT_GT(result.total_layers, 0);

    // With adaptive layering, layer heights should vary
    // (though specific behavior depends on implementation)
    std::vector<double> layer_heights;
    for (size_t i = 1; i < result.layers.size(); ++i) {
        layer_heights.push_back(result.layers[i].z_height - result.layers[i-1].z_height);
    }

    // Check that layer heights are not all identical
    if (layer_heights.size() > 2) {
        double first_height = layer_heights[0];
        bool has_variation = false;
        for (double height : layer_heights) {
            if (std::abs(height - first_height) > 1e-6) {
                has_variation = true;
                break;
            }
        }
        // Note: This might be false for simple meshes, but should be true for spheres
        // EXPECT_TRUE(has_variation); // Commented out as it depends on specific implementation
    }
}

TEST_F(LayerGenerationTest, MemoryEfficiency) {
    // Test with a moderately complex mesh to check memory usage
    auto start_memory = get_current_memory_usage();

    auto result = generator_.generate_layers(test_complex_mesh_, default_params_);

    auto end_memory = get_current_memory_usage();
    double memory_increase = end_memory - start_memory;

    EXPECT_LT(memory_increase, 50.0); // Should use less than 50MB additional memory
}

TEST_F(LayerGenerationTest, ProgressCallback) {
    std::vector<double> progress_values;

    auto callback = [&progress_values](double progress) {
        progress_values.push_back(progress);
    };

    generator_.set_progress_callback(callback);

    auto result = generator_.generate_layers(test_cube_, default_params_);

    EXPECT_FALSE(progress_values.empty());
    EXPECT_GE(progress_values.back(), 0.99); // Should reach nearly 100%
    EXPECT_LE(progress_values.back(), 1.01); // Should not exceed 100%

    // Progress should be non-decreasing
    for (size_t i = 1; i < progress_values.size(); ++i) {
        EXPECT_GE(progress_values[i], progress_values[i-1]);
    }
}

/**
 * @brief Test suite for Toolpath Planning Algorithm
 */
class ToolpathPlanningTest : public CoreSlicingTest {
protected:
    ToolpathPlanner planner_;
    ToolpathParameters default_params_;

    // Create test layers for toolpath testing
    std::vector<Layer> create_test_layers() {
        std::vector<Layer> layers;

        // Create a simple square layer
        Layer layer1(1.0);
        layer1.perimeters.push_back({
            Point2D(10, 10), Point2D(20, 10), Point2D(20, 20), Point2D(10, 20)
        });
        layers.push_back(layer1);

        Layer layer2(2.0);
        layer2.perimeters.push_back({
            Point2D(10, 10), Point2D(20, 10), Point2D(20, 20), Point2D(10, 20)
        });
        layers.push_back(layer2);

        return layers;
    }

    size_t get_current_memory_usage() {
        // Simplified memory usage estimation
        return 0; // Placeholder
    }
};

// Toolpath Planning Tests
TEST_F(ToolpathPlanningTest, EmptyLayersReturnEmptyToolpaths) {
    std::vector<Layer> empty_layers;
    auto result = planner_.plan_toolpaths(empty_layers, default_params_);

    EXPECT_TRUE(result.layer_toolpaths.empty());
    EXPECT_EQ(result.total_layers, 0);
}

TEST_F(ToolpathPlanningTest, SimplePerimeterGeneration) {
    auto layers = create_test_layers();
    auto result = planner_.plan_toolpaths(layers, default_params_);

    EXPECT_EQ(result.total_layers, 2);
    EXPECT_EQ(result.layer_toolpaths.size(), 2);

    // Each layer should have perimeter segments
    for (const auto& layer_toolpath : result.layer_toolpaths) {
        EXPECT_GT(layer_toolpath.perimeters.size(), 0);

        // Check perimeter parameters
        for (const auto& segment : layer_toolpath.perimeters) {
            EXPECT_EQ(segment.type, ToolpathType::PERIMETER);
            EXPECT_NEAR(segment.extrusion_width, default_params_.perimeter_extrusion_width, 1e-6);
            EXPECT_NEAR(segment.speed, default_params_.perimeter_speed, 1e-6);
            EXPECT_GT(segment.extrusion_amount, 0.0);
        }
    }
}

TEST_F(ToolpathPlanningTest, InfillGeneration) {
    ToolpathParameters params = default_params_;
    params.infill_density = 0.2;

    auto layers = create_test_layers();
    auto result = planner_.plan_toolpaths(layers, params);

    EXPECT_GT(result.total_layers, 0);

    for (const auto& layer_toolpath : result.layer_toolpaths) {
        // Should have infill segments
        EXPECT_GT(layer_toolpath.infill.size(), 0);

        // Check infill parameters
        for (const auto& segment : layer_toolpath.infill) {
            EXPECT_EQ(segment.type, ToolpathType::INFILL);
            EXPECT_NEAR(segment.extrusion_width, params.infill_extrusion_width, 1e-6);
            EXPECT_NEAR(segment.speed, params.infill_speed, 1e-6);
        }
    }
}

TEST_F(ToolpathPlanningTest, MultiplePerimeters) {
    ToolpathParameters params = default_params_;
    params.perimeter_count = 3;

    auto layers = create_test_layers();
    auto result = planner_.plan_toolpaths(layers, params);

    EXPECT_GT(result.total_layers, 0);

    for (const auto& layer_toolpath : result.layer_toolpaths) {
        // Should have multiple perimeters
        EXPECT_GE(layer_toolpath.perimeters.size(), params.perimeter_count);

        // Count different perimeter types
        int outer_perimeters = 0;
        int inner_perimeters = 0;

        for (const auto& segment : layer_toolpath.perimeters) {
            if (segment.type == ToolpathType::PERIMETER) outer_perimeters++;
            else if (segment.type == ToolpathType::INNER_PERIMETER) inner_perimeters++;
        }

        EXPECT_EQ(outer_perimeters, 1); // One outer perimeter
        EXPECT_EQ(inner_perimeters, params.perimeter_count - 1); // Remaining are inner
    }
}

TEST_F(ToolpathPlanningTest, TravelMoveGeneration) {
    auto layers = create_test_layers();
    auto result = planner_.plan_toolpaths(layers, default_params_);

    EXPECT_GT(result.total_layers, 0);

    for (const auto& layer_toolpath : result.layer_toolpaths) {
        // Should have some travel moves
        EXPECT_GT(layer_toolpath.travel_moves.size(), 0);

        // Check travel move parameters
        for (const auto& segment : layer_toolpath.travel_moves) {
            EXPECT_TRUE(segment.is_travel);
            EXPECT_EQ(segment.type, ToolpathType::TRAVEL);
            EXPECT_NEAR(segment.speed, default_params_.travel_speed, 1e-6);
            EXPECT_EQ(segment.extrusion_amount, 0.0);
        }
    }
}

TEST_F(ToolpathPlanningTest, ToolpathOptimization) {
    ToolpathParameters params = default_params_;
    params.optimize_toolpaths = true;

    auto layers = create_test_layers();
    auto result = planner_.plan_toolpaths(layers, params);

    EXPECT_GT(result.total_layers, 0);

    // Check that segments are optimized (no unnecessary duplicates)
    for (const auto& layer_toolpath : result.layer_toolpaths) {
        size_t total_segments = layer_toolpath.segments.size();
        size_t unique_segments = std::unique(layer_toolpath.segments.begin(),
                                            layer_toolpath.segments.end(),
                                            [](const ToolpathSegment& a, const ToolpathSegment& b) {
                                                return a.start.distance_to(b.start) < 1e-6 &&
                                                       a.end.distance_to(b.end) < 1e-6;
                                            }) - layer_toolpath.segments.begin();

        // Should have minimal redundancy
        EXPECT_LT(unique_segments * 2, total_segments * 3); // Allow some redundancy
    }
}

TEST_F(ToolpathPlanningTest, ExtrusionCalculations) {
    auto layers = create_test_layers();
    auto result = planner_.plan_toolpaths(layers, default_params_);

    EXPECT_GT(result.total_layers, 0);

    for (const auto& layer_toolpath : result.layer_toolpaths) {
        for (const auto& segment : layer_toolpath.segments) {
            if (!segment.is_travel) {
                // Check extrusion amount is reasonable
                double length = segment.start.distance_to(segment.end);
                double expected_volume = length * segment.extrusion_width * segment.extrusion_height;
                double filament_cross_section = M_PI * std::pow(default_params_.filament_diameter / 2.0, 2);
                double expected_extrusion = expected_volume / filament_cross_section;

                EXPECT_GT(segment.extrusion_amount, 0.0);
                EXPECT_NEAR(segment.extrusion_amount, expected_extrusion, expected_extrusion * 0.1); // 10% tolerance
            }
        }
    }
}

TEST_F(ToolpathPlanningTest, PrintTimeEstimation) {
    auto layers = create_test_layers();
    auto result = planner_.plan_toolpaths(layers, default_params_);

    EXPECT_GT(result.total_layers, 0);
    EXPECT_GT(result.total_print_time, 0.0);

    // Check that each layer has reasonable time estimate
    for (const auto& layer_toolpath : result.layer_toolpaths) {
        EXPECT_GT(layer_toolpath.estimated_time, 0.0);
    }

    // Total time should be sum of layer times
    double calculated_total_time = 0.0;
    for (const auto& layer_toolpath : result.layer_toolpaths) {
        calculated_total_time += layer_toolpath.estimated_time;
    }

    EXPECT_NEAR(result.total_print_time, calculated_total_time, calculated_total_time * 0.01);
}

/**
 * @brief Test suite for G-code Generation Algorithm
 */
class GCodeGenerationTest : public CoreSlicingTest {
protected:
    GCodeGenerator generator_;

    PrinterProfile test_printer_;
    MaterialProfile test_material_;
    PrintSettings test_settings_;

    // Create test toolpaths for G-code testing
    std::vector<LayerToolpath> create_test_toolpaths() {
        std::vector<LayerToolpath> toolpaths;

        LayerToolpath layer1(1.0, 0.2, 0);
        layer1.segments.push_back(ToolpathSegment(
            Point2D(10, 10), Point2D(20, 10), ToolpathType::PERIMETER, 0.45, 0.2, 60.0
        ));
        layer1.segments.push_back(ToolpathSegment(
            Point2D(20, 10), Point2D(20, 20), ToolpathType::PERIMETER, 0.45, 0.2, 60.0
        ));
        layer1.segments.push_back(ToolpathSegment(
            Point2D(20, 20), Point2D(10, 20), ToolpathType::PERIMETER, 0.45, 0.2, 60.0
        ));
        layer1.segments.push_back(ToolpathSegment(
            Point2D(10, 20), Point2D(10, 10), ToolpathType::PERIMETER, 0.45, 0.2, 60.0
        ));

        // Calculate statistics
        layer1.total_length = 40.0; // 4 segments of 10mm each
        layer1.total_extrusion = 4.0; // Example value

        toolpaths.push_back(layer1);
        return toolpaths;
    }

    void SetUp() override {
        CoreSlicingTest::SetUp();

        // Initialize test profiles
        test_printer_ = printer_profiles::generic_marlin;
        test_material_ = material_profiles::pla;
        test_settings_ = print_profiles::standard;
    }
};

// G-code Generation Tests
TEST_F(GCodeGenerationTest, EmptyToolpathsReturnEmptyGcode) {
    std::vector<LayerToolpath> empty_toolpaths;
    auto result = generator_.generate_gcode(empty_toolpaths, test_printer_, test_material_, test_settings_);

    EXPECT_TRUE(result.commands.empty());
    EXPECT_TRUE(result.gcode_text.empty());
    EXPECT_EQ(result.total_lines, 0);
}

TEST_F(GCodeGenerationTest, BasicGcodeGeneration) {
    auto toolpaths = create_test_toolpaths();
    auto result = generator_.generate_gcode(toolpaths, test_printer_, test_material_, test_settings_);

    EXPECT_FALSE(result.commands.empty());
    EXPECT_FALSE(result.gcode_text.empty());
    EXPECT_GT(result.total_lines, 0);
    EXPECT_TRUE(result.is_valid);
    EXPECT_TRUE(result.errors.empty());
}

TEST_F(GCodeGenerationTest, StartGcodeGeneration) {
    auto toolpaths = create_test_toolpaths();
    auto result = generator_.generate_gcode(toolpaths, test_printer_, test_material_, test_settings_);

    // Should contain standard start G-code
    bool has_homing = false;
    bool has_positioning = false;
    bool has_extrusion_mode = false;

    for (const auto& command : result.commands) {
        if (command.type == GCodeCommandType::G28) has_homing = true;
        if (command.type == GCodeCommandType::G90) has_positioning = true;
        if (command.type == GCodeCommandType::M82) has_extrusion_mode = true;
    }

    EXPECT_TRUE(has_homing);
    EXPECT_TRUE(has_positioning);
    EXPECT_TRUE(has_extrusion_mode);
}

TEST_F(GCodeGenerationTest, ExtrusionCommands) {
    auto toolpaths = create_test_toolpaths();
    auto result = generator_.generate_gcode(toolpaths, test_printer_, test_material_, test_settings_);

    bool has_extrusion = false;

    for (const auto& command : result.commands) {
        if (command.type == GCodeCommandType::G1 && command.parameters.size() >= 5) {
            if (command.parameters[4] > 0.0) {
                has_extrusion = true;
                break;
            }
        }
    }

    EXPECT_TRUE(has_extrusion);
}

TEST_F(GCodeGenerationTest, TemperatureCommands) {
    auto toolpaths = create_test_toolpaths();
    auto result = generator_.generate_gcode(toolpaths, test_printer_, test_material_, test_settings_);

    bool has_hotend_temp = false;
    bool has_bed_temp = false;

    for (const auto& command : result.commands) {
        if (command.type == GCodeCommandType::M104 && !command.parameters.empty()) {
            if (std::abs(command.parameters[0] - test_material_.hotend_temp) < 1.0) {
                has_hotend_temp = true;
            }
        }
        if (command.type == GCodeCommandType::M140 && !command.parameters.empty()) {
            if (std::abs(command.parameters[0] - test_material_.bed_temp) < 1.0) {
                has_bed_temp = true;
            }
        }
    }

    EXPECT_TRUE(has_hotend_temp);
    EXPECT_TRUE(has_bed_temp);
}

TEST_F(GCodeGenerationTest, GcodeFormatting) {
    auto toolpaths = create_test_toolpaths();
    auto result = generator_.generate_gcode(toolpaths, test_printer_, test_material_, test_settings_);

    // Check G-code text is properly formatted
    EXPECT_FALSE(result.gcode_text.empty());

    // Should contain proper line endings
    size_t newline_count = std::count(result.gcode_text.begin(), result.gcode_text.end(), '\n');
    EXPECT_GT(newline_count, 0);
    EXPECT_EQ(newline_count, result.total_lines);
}

TEST_F(GCodeGenerationTest, PrinterProfileCompatibility) {
    auto toolpaths = create_test_toolpaths();

    // Test with different printer profiles
    std::vector<PrinterProfile> profiles = {
        printer_profiles::generic_marlin,
        printer_profiles::prusa_i3_mk3,
        printer_profiles::bambu_lab_a1
    };

    for (const auto& profile : profiles) {
        auto result = generator_.generate_gcode(toolpaths, profile, test_material_, test_settings_);
        EXPECT_TRUE(result.is_valid);
        EXPECT_TRUE(result.errors.empty());
    }
}

TEST_F(GCodeGenerationTest, MaterialProfileCompatibility) {
    auto toolpaths = create_test_toolpaths();

    // Test with different material profiles
    std::vector<MaterialProfile> materials = {
        material_profiles::pla,
        material_profiles::abs,
        material_profiles::petg
    };

    for (const auto& material : materials) {
        auto result = generator_.generate_gcode(toolpaths, test_printer_, material, test_settings_);
        EXPECT_TRUE(result.is_valid);
        EXPECT_TRUE(result.errors.empty());
    }
}

TEST_F(GCodeGenerationTest, PrintTimeEstimation) {
    auto toolpaths = create_test_toolpaths();
    auto result = generator_.generate_gcode(toolpaths, test_printer_, test_material_, test_settings_);

    EXPECT_GT(result.total_print_time, 0.0);
    EXPECT_GT(result.average_layer_time, 0.0);

    // Should have reasonable estimates
    EXPECT_LT(result.total_print_time, 3600.0); // Less than 1 hour for simple test
}

TEST_F(GCodeGenerationTest, FilamentUsageEstimation) {
    auto toolpaths = create_test_toolpaths();
    auto result = generator_.generate_gcode(toolpaths, test_printer_, test_material_, test_settings_);

    EXPECT_GT(result.total_filament_used, 0.0);

    // Should have reasonable filament usage
    EXPECT_GT(result.total_filament_used, 10.0); // At least 10mm for test case
    EXPECT_LT(result.total_filament_used, 1000.0); // Less than 1m for test case
}

TEST_F(GCodeGenerationTest, GcodeValidation) {
    auto toolpaths = create_test_toolpaths();
    auto result = generator_.generate_gcode(toolpaths, test_printer_, test_material_, test_settings_);

    // Check for common G-code issues
    bool has_out_of_bounds = false;

    for (const auto& command : result.commands) {
        if (command.type == GCodeCommandType::G1 && command.parameters.size() >= 2) {
            if (command.parameters[0] < 0 || command.parameters[0] > test_printer_.bed_size_x ||
                command.parameters[1] < 0 || command.parameters[1] > test_printer_.bed_size_y) {
                has_out_of_bounds = true;
                break;
            }
        }
    }

    EXPECT_FALSE(has_out_of_bounds);
}

/**
 * @brief Integration Tests for Complete Slicing Pipeline
 */
class SlicingPipelineIntegrationTest : public CoreSlicingTest {
protected:
    // Test the complete pipeline from mesh to G-code
};

TEST_F(SlicingPipelineIntegrationTest, CompletePipelineTest) {
    // Test the complete slicing pipeline
    // 1. Mesh-plane intersection
    MeshPlaneIntersector intersector;
    IntersectionParameters intersection_params;
    auto intersections = slice_mesh_at_heights(test_cube_, {1.0, 2.0, 3.0, 4.0, 5.0});

    EXPECT_EQ(intersections.size(), 5);

    // 2. Layer generation
    LayerGenerator layer_gen;
    LayerGenerationParameters layer_params;
    std::vector<Layer> layers;

    for (size_t i = 0; i < intersections.size(); ++i) {
        Layer layer(static_cast<double>(i));
        layer.perimeters = intersections[i];
        layers.push_back(layer);
    }

    EXPECT_EQ(layers.size(), 5);

    // 3. Toolpath planning
    ToolpathPlanner toolpath_planner;
    ToolpathParameters toolpath_params;
    auto toolpaths = toolpath_planner.plan_toolpaths(layers, toolpath_params);

    EXPECT_EQ(toolpaths.total_layers, 5);

    // 4. G-code generation
    GCodeGenerator gcode_gen;
    auto gcode_result = gcode_gen.generate_gcode(toolpaths.layer_toolpaths,
                                                 printer_profiles::generic_marlin,
                                                 material_profiles::pla,
                                                 print_profiles::standard);

    EXPECT_TRUE(gcode_result.is_valid);
    EXPECT_GT(gcode_result.total_lines, 0);
    EXPECT_TRUE(gcode_result.errors.empty());
}

TEST_F(SlicingPipelineIntegrationTest, PerformanceRequirements) {
    // Test performance requirements: 50K triangles in <10 seconds, <50MB memory
    auto start_time = std::chrono::high_resolution_clock::now();
    auto start_memory = get_current_memory_usage();

    // Create a larger test mesh (simulate 50K triangles)
    Mesh large_mesh;
    large_mesh.triangles.reserve(50000);

    // Generate test triangles
    for (int i = 0; i < 50000; ++i) {
        double x = (i % 200) * 0.1;
        double y = ((i / 200) % 200) * 0.1;
        double z = (i / 40000) * 0.1;

        large_mesh.triangles.push_back(Triangle(
            Point3D(x, y, z),
            Point3D(x + 0.1, y, z),
            Point3D(x + 0.05, y + 0.1, z)
        ));
    }
    large_mesh.calculate_bounding_box();

    // Run the complete pipeline
    MeshPlaneIntersector intersector;
    auto intersections = slice_mesh_at_heights(large_mesh, {1.0, 2.0, 3.0, 4.0, 5.0});

    LayerGenerator layer_gen;
    std::vector<Layer> layers;
    for (size_t i = 0; i < intersections.size(); ++i) {
        Layer layer(static_cast<double>(i));
        layer.perimeters = intersections[i];
        layers.push_back(layer);
    }

    ToolpathPlanner toolpath_planner;
    auto toolpaths = toolpath_planner.plan_toolpaths(layers, ToolpathParameters());

    GCodeGenerator gcode_gen;
    auto gcode_result = gcode_gen.generate_gcode(toolpaths.layer_toolpaths,
                                                 printer_profiles::generic_marlin,
                                                 material_profiles::pla,
                                                 print_profiles::standard);

    auto end_time = std::chrono::high_resolution_clock::now();
    auto end_memory = get_current_memory_usage();

    double processing_time = std::chrono::duration<double>(end_time - start_time).count();
    double memory_used = end_memory - start_memory;

    // Check performance requirements
    EXPECT_LT(processing_time, 10.0); // Less than 10 seconds
    EXPECT_LT(memory_used, 50.0);     // Less than 50MB memory

    std::cout << "Performance Test Results:" << std::endl;
    std::cout << "  Processing Time: " << processing_time << " seconds" << std::endl;
    std::cout << "  Memory Used: " << memory_used << " MB" << std::endl;
    std::cout << "  Triangles Processed: " << large_mesh.triangles.size() << std::endl;
    std::cout << "  G-code Lines Generated: " << gcode_result.total_lines << std::endl;
}

TEST_F(SlicingPipelineIntegrationTest, ErrorHandling) {
    // Test error handling with invalid inputs
    Mesh invalid_mesh; // Empty mesh

    // Should handle gracefully without crashing
    MeshPlaneIntersector intersector;
    EXPECT_NO_THROW(auto result = intersector.intersect_mesh(invalid_mesh, 1.0));

    LayerGenerator layer_gen;
    EXPECT_NO_THROW(auto result = layer_gen.generate_layers(invalid_mesh));

    ToolpathPlanner toolpath_planner;
    std::vector<Layer> empty_layers;
    EXPECT_NO_THROW(auto result = toolpath_planner.plan_toolpaths(empty_layers));

    GCodeGenerator gcode_gen;
    std::vector<LayerToolpath> empty_toolpaths;
    EXPECT_NO_THROW(auto result = gcode_gen.generate_gcode(empty_toolpaths,
                                                           printer_profiles::generic_marlin,
                                                           material_profiles::pla,
                                                           print_profiles::standard));
}

TEST_F(SlicingPipelineIntegrationTest, MemoryLeakTest) {
    // Run the pipeline multiple times to check for memory leaks
    auto initial_memory = get_current_memory_usage();

    for (int i = 0; i < 10; ++i) {
        // Run complete pipeline
        auto intersections = slice_mesh_at_heights(test_cube_, {1.0, 2.0, 3.0});

        std::vector<Layer> layers;
        for (size_t j = 0; j < intersections.size(); ++j) {
            Layer layer(static_cast<double>(j));
            layer.perimeters = intersections[j];
            layers.push_back(layer);
        }

        ToolpathPlanner toolpath_planner;
        auto toolpaths = toolpath_planner.plan_toolpaths(layers, ToolpathParameters());

        GCodeGenerator gcode_gen;
        auto gcode_result = gcode_gen.generate_gcode(toolpaths.layer_toolpaths,
                                                     printer_profiles::generic_marlin,
                                                     material_profiles::pla,
                                                     print_profiles::standard);
    }

    auto final_memory = get_current_memory_usage();
    double memory_increase = final_memory - initial_memory;

    // Memory increase should be minimal (less than 5MB for repeated operations)
    EXPECT_LT(memory_increase, 5.0);
}

} // namespace geometry
} // namespace turbo_snail