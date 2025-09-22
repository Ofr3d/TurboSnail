/**
 * @file test_viewer.cpp
 * @brief Unit tests for 3D viewer component
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "mesh_generator.hpp"
#include "gcode_validator.hpp"
#include "input/viewer.hpp"

using namespace turbo_snail::testing;

class ViewerTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("viewer_test");
        viewer_ = std::make_unique<input::Viewer>();

        // Create test meshes
        cube_stl_ = generate_cube_stl(temp_dir_->get_path("test_cube.stl"), 10.0);
        sphere_stl_ = generate_sphere_stl(temp_dir_->get_path("test_sphere.stl"), 5.0);
    }

    void TearDown() override {
        viewer_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<input::Viewer> viewer_;
    std::string cube_stl_;
    std::string sphere_stl_;
};

// Test Viewer initialization
TURBOSNAIL_TEST_F(ViewerTest, Viewer_Initialization) {
    EXPECT_TRUE(viewer_->is_initialized());
    EXPECT_FALSE(viewer_->has_mesh());
    EXPECT_EQ(viewer_->get_mesh_count(), 0);
    EXPECT_TRUE(viewer_->get_view_settings().is_valid());
}

// Test Viewer settings
TURBOSNAIL_TEST_F(ViewerTest, Viewer_Settings) {
    auto settings = viewer_->get_view_settings();

    // Test default settings
    EXPECT_NEAR(settings.camera_distance, 100.0, 1e-6);
    EXPECT_NEAR(settings.fov, 45.0, 1e-6);
    EXPECT_NEAR(settings.near_plane, 0.1, 1e-6);
    EXPECT_NEAR(settings.far_plane, 1000.0, 1e-6);
    EXPECT_TRUE(settings.show_grid);
    EXPECT_TRUE(settings.show_axes);
    EXPECT_TRUE(settings.show_wireframe);
    EXPECT_TRUE(settings.enable_lighting);

    // Test settings modification
    settings.camera_distance = 150.0;
    settings.fov = 60.0;
    settings.show_grid = false;
    settings.show_axes = false;

    viewer_->set_view_settings(settings);
    auto updated_settings = viewer_->get_view_settings();

    EXPECT_NEAR(updated_settings.camera_distance, 150.0, 1e-6);
    EXPECT_NEAR(updated_settings.fov, 60.0, 1e-6);
    EXPECT_FALSE(updated_settings.show_grid);
    EXPECT_FALSE(updated_settings.show_axes);
}

// Test Camera operations
TURBOSNAIL_TEST_F(ViewerTest, Viewer_Camera) {
    auto camera = viewer_->get_camera();

    // Test default camera position
    EXPECT_NEAR(camera.position.x, 50.0, 1e-6);
    EXPECT_NEAR(camera.position.y, 50.0, 1e-6);
    EXPECT_NEAR(camera.position.z, 50.0, 1e-6);

    // Test camera target
    EXPECT_NEAR(camera.target.x, 0.0, 1e-6);
    EXPECT_NEAR(camera.target.y, 0.0, 1e-6);
    EXPECT_NEAR(camera.target.z, 0.0, 1e-6);

    // Test camera up vector
    EXPECT_NEAR(camera.up.x, 0.0, 1e-6);
    EXPECT_NEAR(camera.up.y, 0.0, 1e-6);
    EXPECT_NEAR(camera.up.z, 1.0, 1e-6);

    // Test camera movement
    viewer_->camera_move_to({10.0, 20.0, 30.0}, {0.0, 0.0, 0.0});
    auto moved_camera = viewer_->get_camera();

    EXPECT_NEAR(moved_camera.position.x, 10.0, 1e-6);
    EXPECT_NEAR(moved_camera.position.y, 20.0, 1e-6);
    EXPECT_NEAR(moved_camera.position.z, 30.0, 1e-6);

    // Test camera rotation
    viewer_->camera_rotate(45.0, 30.0); // yaw, pitch
    auto rotated_camera = viewer_->get_camera();
    EXPECT_TRUE(rotated_camera.is_valid());
}

// Test Viewport operations
TURBOSNAIL_TEST_F(ViewerTest, Viewer_Viewport) {
    auto viewport = viewer_->get_viewport();

    // Test default viewport
    EXPECT_GT(viewport.width, 0);
    EXPECT_GT(viewport.height, 0);
    EXPECT_GT(viewport.aspect_ratio, 0.0);

    // Test viewport resizing
    viewer_->resize_viewport(800, 600);
    auto resized_viewport = viewer_->get_viewport();

    EXPECT_EQ(resized_viewport.width, 800);
    EXPECT_EQ(resized_viewport.height, 600);
    EXPECT_NEAR(resized_viewport.aspect_ratio, 800.0/600.0, 1e-6);

    // Test viewport projection matrix
    auto projection_matrix = viewer_->get_projection_matrix();
    EXPECT_EQ(projection_matrix.size(), 16); // 4x4 matrix
}

// Test Mesh loading in viewer
TURBOSNAIL_TEST_F(ViewerTest, Viewer_LoadMesh) {
    EXPECT_FALSE(viewer_->has_mesh());
    EXPECT_EQ(viewer_->get_mesh_count(), 0);

    // Load cube mesh
    bool loaded = viewer_->load_mesh(cube_stl_);
    EXPECT_TRUE(loaded);
    EXPECT_TRUE(viewer_->has_mesh());
    EXPECT_EQ(viewer_->get_mesh_count(), 1);

    // Check mesh properties
    auto mesh_info = viewer_->get_mesh_info(0);
    EXPECT_TRUE(mesh_info.is_valid);
    EXPECT_GT(mesh_info.triangle_count, 0);
    EXPECT_GT(mesh_info.vertex_count, 0);
    EXPECT_GT(mesh_info.bounding_box.volume(), 0.0);

    // Load second mesh
    bool loaded_second = viewer_->load_mesh(sphere_stl_);
    EXPECT_TRUE(loaded_second);
    EXPECT_EQ(viewer_->get_mesh_count(), 2);
}

// Test Mesh operations in viewer
TURBOSNAIL_TEST_F(ViewerTest, Viewer_MeshOperations) {
    // Load a mesh first
    viewer_->load_mesh(cube_stl_);

    // Test mesh selection
    EXPECT_FALSE(viewer_->is_mesh_selected(0));
    viewer_->select_mesh(0);
    EXPECT_TRUE(viewer_->is_mesh_selected(0));

    // Test mesh visibility
    EXPECT_TRUE(viewer_->is_mesh_visible(0));
    viewer_->set_mesh_visibility(0, false);
    EXPECT_FALSE(viewer_->is_mesh_visible(0));

    // Test mesh transformation
    auto original_bbox = viewer_->get_mesh_info(0).bounding_box;

    viewer_->translate_mesh(0, {5.0, 10.0, 15.0});
    viewer_->scale_mesh(0, 2.0);
    viewer_->rotate_mesh(0, {0.0, 0.0, 1.0}, M_PI/2.0);

    auto transformed_info = viewer_->get_mesh_info(0);
    EXPECT_TRUE(transformed_info.is_valid);
    // The transformed mesh should have different bounding box
    EXPECT_FALSE(transformed_info.bounding_box.volume() == original_bbox.volume());
}

// Test View modes
TURBOSNAIL_TEST_F(ViewerTest, Viewer_ViewModes) {
    viewer_->load_mesh(cube_stl_);

    // Test solid view mode
    viewer_->set_view_mode(input::ViewMode::SOLID);
    EXPECT_EQ(viewer_->get_view_mode(), input::ViewMode::SOLID);

    // Test wireframe view mode
    viewer_->set_view_mode(input::ViewMode::WIREFRAME);
    EXPECT_EQ(viewer_->get_view_mode(), input::ViewMode::WIREFRAME);

    // Test transparent view mode
    viewer_->set_view_mode(input::ViewMode::TRANSPARENT);
    EXPECT_EQ(viewer_->get_view_mode(), input::ViewMode::TRANSPARENT);

    // Test points view mode
    viewer_->set_view_mode(input::ViewMode::POINTS);
    EXPECT_EQ(viewer_->get_view_mode(), input::ViewMode::POINTS);
}

// Test Projection modes
TURBOSNAIL_TEST_F(ViewerTest, Viewer_ProjectionModes) {
    // Test perspective projection
    viewer_->set_projection_mode(input::ProjectionMode::PERSPECTIVE);
    EXPECT_EQ(viewer_->get_projection_mode(), input::ProjectionMode::PERSPECTIVE);

    // Test orthographic projection
    viewer_->set_projection_mode(input::ProjectionMode::ORTHOGRAPHIC);
    EXPECT_EQ(viewer_->get_projection_mode(), input::ProjectionMode::ORTHOGRAPHIC);

    // Test isometric projection
    viewer_->set_projection_mode(input::ProjectionMode::ISOMETRIC);
    EXPECT_EQ(viewer_->get_projection_mode(), input::ProjectionMode::ISOMETRIC);
}

// Test Lighting settings
TURBOSNAIL_TEST_F(ViewerTest, Viewer_Lighting) {
    auto lighting = viewer_->get_lighting_settings();

    // Test default lighting
    EXPECT_NEAR(lighting.ambient_intensity, 0.3, 1e-6);
    EXPECT_NEAR(lighting.diffuse_intensity, 0.7, 1e-6);
    EXPECT_NEAR(lighting.specular_intensity, 0.2, 1e-6);
    EXPECT_NEAR(lighting.light_direction.x, -1.0, 1e-6);
    EXPECT_NEAR(lighting.light_direction.y, -1.0, 1e-6);
    EXPECT_NEAR(lighting.light_direction.z, -1.0, 1e-6);

    // Test lighting modification
    lighting.ambient_intensity = 0.5;
    lighting.diffuse_intensity = 0.8;
    lighting.light_direction = {0.0, 0.0, -1.0};

    viewer_->set_lighting_settings(lighting);
    auto updated_lighting = viewer_->get_lighting_settings();

    EXPECT_NEAR(updated_lighting.ambient_intensity, 0.5, 1e-6);
    EXPECT_NEAR(updated_lighting.diffuse_intensity, 0.8, 1e-6);
    EXPECT_NEAR(updated_lighting.light_direction.x, 0.0, 1e-6);
    EXPECT_NEAR(updated_lighting.light_direction.y, 0.0, 1e-6);
    EXPECT_NEAR(updated_lighting.light_direction.z, -1.0, 1e-6);
}

// Test Color settings
TURBOSNAIL_TEST_F(ViewerTest, Viewer_Colors) {
    auto colors = viewer_->get_color_settings();

    // Test default colors
    EXPECT_EQ(colors.background, input::Color{32, 32, 32, 255}); // Dark gray
    EXPECT_EQ(colors.grid, input::Color{64, 64, 64, 255}); // Medium gray
    EXPECT_EQ(colors.axes_x, input::Color{255, 0, 0, 255}); // Red
    EXPECT_EQ(colors.axes_y, input::Color{0, 255, 0, 255}); // Green
    EXPECT_EQ(colors.axes_z, input::Color{0, 0, 255, 255}); // Blue
    EXPECT_EQ(colors.mesh_default, input::Color{128, 128, 128, 255}); // Gray
    EXPECT_EQ(colors.mesh_selected, input::Color{255, 255, 0, 255}); // Yellow

    // Test color modification
    colors.background = input::Color{255, 255, 255, 255}; // White
    colors.mesh_default = input::Color{0, 128, 255, 255}; // Blue

    viewer_->set_color_settings(colors);
    auto updated_colors = viewer_->get_color_settings();

    EXPECT_EQ(updated_colors.background, input::Color{255, 255, 255, 255});
    EXPECT_EQ(updated_colors.mesh_default, input::Color{0, 128, 255, 255});
}

// Test Grid settings
TURBOSNAIL_TEST_F(ViewerTest, Viewer_Grid) {
    auto grid = viewer_->get_grid_settings();

    // Test default grid
    EXPECT_TRUE(grid.enabled);
    EXPECT_EQ(grid.size, 100);
    EXPECT_EQ(grid.spacing, 10);
    EXPECT_NEAR(grid.opacity, 0.5, 1e-6);
    EXPECT_EQ(grid.subdivisions, 10);

    // Test grid modification
    grid.size = 200;
    grid.spacing = 20;
    grid.enabled = false;

    viewer_->set_grid_settings(grid);
    auto updated_grid = viewer_->get_grid_settings();

    EXPECT_EQ(updated_grid.size, 200);
    EXPECT_EQ(updated_grid.spacing, 20);
    EXPECT_FALSE(updated_grid.enabled);
}

// Test Slicing plane
TURBOSNAIL_TEST_F(ViewerTest, Viewer_SlicingPlane) {
    EXPECT_FALSE(viewer_->is_slicing_plane_enabled());

    // Enable slicing plane
    viewer_->enable_slicing_plane(true);
    EXPECT_TRUE(viewer_->is_slicing_plane_enabled());

    // Test slicing plane position
    viewer_->set_slicing_plane_position(5.0);
    EXPECT_NEAR(viewer_->get_slicing_plane_position(), 5.0, 1e-6);

    // Test slicing plane normal
    viewer_->set_slicing_plane_normal({0.0, 0.0, 1.0});
    auto normal = viewer_->get_slicing_plane_normal();
    EXPECT_NEAR(normal.x, 0.0, 1e-6);
    EXPECT_NEAR(normal.y, 0.0, 1e-6);
    EXPECT_NEAR(normal.z, 1.0, 1e-6);

    // Disable slicing plane
    viewer_->enable_slicing_plane(false);
    EXPECT_FALSE(viewer_->is_slicing_plane_enabled());
}

// Test Performance monitoring
TURBOSNAIL_TEST_F(ViewerTest, Viewer_Performance) {
    auto perf = viewer_->get_performance_metrics();

    // Test performance metrics
    EXPECT_GE(perf.frame_time_ms, 0.0);
    EXPECT_GE(perp.fps, 0.0);
    EXPECT_GE(perf.triangle_count, 0);
    EXPECT_GE(perp.draw_calls, 0);

    // Reset performance metrics
    viewer_->reset_performance_metrics();
    auto reset_perf = viewer_->get_performance_metrics();

    EXPECT_EQ(reset_perf.frame_time_ms, 0.0);
    EXPECT_EQ(reset_perf.fps, 0.0);
    EXPECT_EQ(reset_perf.triangle_count, 0);
    EXPECT_EQ(reset_perf.draw_calls, 0);
}

// Test View presets
TURBOSNAIL_TEST_F(ViewerTest, Viewer_ViewPresets) {
    viewer_->load_mesh(cube_stl_);

    // Test front view
    viewer_->set_view_preset(input::ViewPreset::FRONT);
    auto front_camera = viewer_->get_camera();
    EXPECT_TRUE(front_camera.is_valid());

    // Test top view
    viewer_->set_view_preset(input::ViewPreset::TOP);
    auto top_camera = viewer_->get_camera();
    EXPECT_TRUE(top_camera.is_valid());

    // Test side view
    viewer_->set_view_preset(input::ViewPreset::SIDE);
    auto side_camera = viewer_->get_camera();
    EXPECT_TRUE(side_camera.is_valid());

    // Test isometric view
    viewer_->set_view_preset(input::ViewPreset::ISOMETRIC);
    auto iso_camera = viewer_->get_camera();
    EXPECT_TRUE(iso_camera.is_valid());
}

// Test Error handling
TURBOSNAIL_TEST_F(ViewerTest, Viewer_ErrorHandling) {
    // Test loading invalid file
    bool loaded = viewer_->load_mesh("nonexistent.stl");
    EXPECT_FALSE(loaded);

    // Test invalid mesh index
    EXPECT_FALSE(viewer_->is_mesh_selected(-1));
    EXPECT_FALSE(viewer_->is_mesh_selected(999));

    // Test invalid viewport size
    EXPECT_FALSE(viewer_->resize_viewport(0, 0));
    EXPECT_FALSE(viewer_->resize_viewport(-1, 100));

    // Test invalid mesh operations
    EXPECT_FALSE(viewer_->select_mesh(-1));
    EXPECT_FALSE(viewer_->set_mesh_visibility(-1, false));
    EXPECT_FALSE(viewer_->translate_mesh(-1, {0.0, 0.0, 0.0}));
}

// Test Viewer state management
TURBOSNAIL_TEST_F(ViewerTest, Viewer_StateManagement) {
    // Load mesh and set up some state
    viewer_->load_mesh(cube_stl_);
    viewer_->select_mesh(0);
    viewer_->set_view_mode(input::ViewMode::WIREFRAME);
    viewer_->set_projection_mode(input::ProjectionMode::ORTHOGRAPHIC);

    // Save state
    auto state = viewer_->save_state();
    EXPECT_TRUE(state.is_valid());

    // Reset viewer
    viewer_->reset();
    EXPECT_FALSE(viewer_->has_mesh());
    EXPECT_EQ(viewer_->get_view_mode(), input::ViewMode::SOLID);
    EXPECT_EQ(viewer_->get_projection_mode(), input::ProjectionMode::PERSPECTIVE);

    // Restore state
    EXPECT_TRUE(viewer_->restore_state(state));
    EXPECT_TRUE(viewer_->has_mesh());
    EXPECT_TRUE(viewer_->is_mesh_selected(0));
    EXPECT_EQ(viewer_->get_view_mode(), input::ViewMode::WIREFRAME);
    EXPECT_EQ(viewer_->get_projection_mode(), input::ProjectionMode::ORTHOGRAPHIC);
}

// Test Viewer performance
TURBOSNAIL_PERFORMANCE_TEST_F(ViewerTest, ViewerLoadMeshPerformance, 100.0) {
    PerformanceTimer timer;

    bool loaded = viewer_->load_mesh(cube_stl_);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("ViewerLoadMeshPerformance", elapsed, 100.0);
    EXPECT_TRUE(loaded);
}

TURBOSNAIL_PERFORMANCE_TEST_F(ViewerTest, ViewerRenderPerformance, 50.0) {
    viewer_->load_mesh(cube_stl_);

    PerformanceTimer timer;

    // Simulate render operations
    for (int i = 0; i < 100; ++i) {
        viewer_->camera_rotate(1.0, 0.0);
        viewer_->get_projection_matrix();
        viewer_->get_view_matrix();
    }

    double elapsed = timer.elapsed_ms();
    TURBOSNAIL_ASSERT_PERFORMANCE_LE("ViewerRenderPerformance", elapsed, 50.0);
}

// Test Viewer serialization
TURBOSNAIL_TEST_F(ViewerTest, Viewer_Serialization) {
    viewer_->load_mesh(cube_stl_);
    viewer_->select_mesh(0);
    viewer_->set_view_mode(input::ViewMode::WIREFRAME);

    // Test serialization
    auto json = viewer_->to_json();
    EXPECT_TRUE(json.is_object());
    EXPECT_TRUE(json.contains("settings"));
    EXPECT_TRUE(json.contains("camera"));
    EXPECT_TRUE(json.contains("meshes"));

    // Test deserialization
    input::Viewer new_viewer;
    EXPECT_TRUE(new_viewer.from_json(json));

    EXPECT_EQ(new_viewer.get_mesh_count(), viewer_->get_mesh_count());
    EXPECT_EQ(new_viewer.get_view_mode(), viewer_->get_view_mode());
    EXPECT_TRUE(new_viewer.is_mesh_selected(0));
}