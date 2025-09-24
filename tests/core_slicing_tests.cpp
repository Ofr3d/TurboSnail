/**
 * @file core_slicing_tests.cpp
 * @brief Implementation of Core Slicing Algorithm Tests
 */

#include "core_slicing_tests.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <random>

// Test mesh creation utilities
turbo_snail::geometry::Mesh create_test_cube(double size, int divisions) {
    turbo_snail::geometry::Mesh mesh;

    // Create a cube with the specified number of divisions
    double step = size / divisions;

    for (int i = 0; i < divisions; ++i) {
        for (int j = 0; j < divisions; ++j) {
            for (int k = 0; k < divisions; ++k) {
                // Create a small cube at this position
                double x0 = i * step - size / 2;
                double y0 = j * step - size / 2;
                double z0 = k * step - size / 2;
                double x1 = (i + 1) * step - size / 2;
                double y1 = (j + 1) * step - size / 2;
                double z1 = (k + 1) * step - size / 2;

                // Create 12 triangles for the cube (2 per face)
                // Bottom face
                mesh.triangles.push_back({
                    {x0, y0, z0}, {x1, y0, z0}, {x0, y1, z0}
                });
                mesh.triangles.push_back({
                    {x1, y1, z0}, {x0, y1, z0}, {x1, y0, z0}
                });

                // Top face
                mesh.triangles.push_back({
                    {x0, y0, z1}, {x0, y1, z1}, {x1, y0, z1}
                });
                mesh.triangles.push_back({
                    {x1, y1, z1}, {x1, y0, z1}, {x0, y1, z1}
                });

                // Front face
                mesh.triangles.push_back({
                    {x0, y0, z0}, {x1, y0, z0}, {x0, y0, z1}
                });
                mesh.triangles.push_back({
                    {x1, y0, z1}, {x0, y0, z1}, {x1, y0, z0}
                });

                // Back face
                mesh.triangles.push_back({
                    {x0, y1, z0}, {x0, y1, z1}, {x1, y1, z0}
                });
                mesh.triangles.push_back({
                    {x1, y1, z1}, {x1, y1, z0}, {x0, y1, z1}
                });

                // Left face
                mesh.triangles.push_back({
                    {x0, y0, z0}, {x0, y1, z0}, {x0, y0, z1}
                });
                mesh.triangles.push_back({
                    {x0, y1, z1}, {x0, y0, z1}, {x0, y1, z0}
                });

                // Right face
                mesh.triangles.push_back({
                    {x1, y0, z0}, {x1, y0, z1}, {x1, y1, z0}
                });
                mesh.triangles.push_back({
                    {x1, y1, z1}, {x1, y1, z0}, {x1, y0, z1}
                });
            }
        }
    }

    return mesh;
}

turbo_snail::geometry::Mesh create_test_sphere(double radius, int resolution) {
    turbo_snail::geometry::Mesh mesh;

    // Create a sphere using spherical coordinates
    for (int i = 0; i < resolution; ++i) {
        double phi1 = M_PI * i / resolution;
        double phi2 = M_PI * (i + 1) / resolution;

        for (int j = 0; j < resolution; ++j) {
            double theta1 = 2 * M_PI * j / resolution;
            double theta2 = 2 * M_PI * (j + 1) / resolution;

            // Calculate vertices
            double x1 = radius * sin(phi1) * cos(theta1);
            double y1 = radius * sin(phi1) * sin(theta1);
            double z1 = radius * cos(phi1);

            double x2 = radius * sin(phi1) * cos(theta2);
            double y2 = radius * sin(phi1) * sin(theta2);
            double z2 = radius * cos(phi1);

            double x3 = radius * sin(phi2) * cos(theta1);
            double y3 = radius * sin(phi2) * sin(theta1);
            double z3 = radius * cos(phi2);

            double x4 = radius * sin(phi2) * cos(theta2);
            double y4 = radius * sin(phi2) * sin(theta2);
            double z4 = radius * cos(phi2);

            // Create two triangles for this quad
            mesh.triangles.push_back({{x1, y1, z1}, {x2, y2, z2}, {x3, y3, z3}});
            mesh.triangles.push_back({{x2, y2, z2}, {x4, y4, z4}, {x3, y3, z3}});
        }
    }

    return mesh;
}

// Test printer profile creation
turbo_snail::geometry::PrinterProfile create_test_printer_profile() {
    turbo_snail::geometry::PrinterProfile profile;
    profile.name = "Test Printer";
    profile.nozzle_diameter = 0.4;
    profile.bed_size = {220.0, 220.0};
    profile.max_print_height = 250.0;
    profile.retraction_settings = {1.0, 25.0, 40.0};
    profile.temperature_limits = {180.0, 300.0};
    profile.max_feed_rates = {150.0, 120.0, 12.0};
    profile.acceleration_limits = {1000.0, 1000.0, 100.0};
    profile.jerk_limits = {8.0, 8.0, 0.5};
    return profile;
}

// Test material profile creation
turbo_snail::geometry::MaterialProfile create_test_material_profile() {
    turbo_snail::geometry::MaterialProfile material;
    material.name = "Test PLA";
    material.type = "PLA";
    material.filament_diameter = 1.75;
    material.density = 1.24;
    material.temperature = {200.0, 60.0};
    material.cooling_settings = {100.0, 0.8, 5.0};
    material.flow_rate = 1.0;
    material.retraction_settings = {1.0, 25.0, 40.0};
    return material;
}

// Test print settings creation
turbo_snail::geometry::PrintSettings create_test_print_settings() {
    turbo_snail::geometry::PrintSettings settings;
    settings.layer_height = 0.2;
    settings.first_layer_height = 0.3;
    settings.extrusion_width = 0.4;
    settings.perimeters = 2;
    settings.infill_density = 0.2;
    settings.infill_pattern = turbo_snail::geometry::InfillPattern::GRID;
    settings.support_density = 0.15;
    settings.brim_width = 0.0;
    settings.raft_layers = 0;
    settings.skirt_loops = 2;
    settings.skirt_distance = 6.0;
    return settings;
}

// Test layer creation utility
std::vector<turbo_snail::geometry::Layer> create_test_layers(
    const turbo_snail::geometry::Mesh& mesh,
    int layer_count) {

    std::vector<turbo_snail::geometry::Layer> layers;

    for (int i = 0; i < layer_count; ++i) {
        turbo_snail::geometry::Layer layer;
        layer.height = 0.2;
        layer.z_position = (i + 1) * layer.height;

        // Create a simple square contour for each layer
        turbo_snail::geometry::Polygon contour;
        contour.vertices = {
            {-5.0, -5.0},
            {5.0, -5.0},
            {5.0, 5.0},
            {-5.0, 5.0}
        };
        contour.is_closed = true;

        layer.contours.push_back(contour);
        layers.push_back(layer);
    }

    return layers;
}

// Test toolpath creation utility
std::vector<turbo_snail::geometry::LayerToolpath> create_test_toolpaths(
    const turbo_snail::geometry::Mesh& mesh,
    int layer_count) {

    std::vector<turbo_snail::geometry::LayerToolpath> toolpaths;

    for (int i = 0; i < layer_count; ++i) {
        turbo_snail::geometry::LayerToolpath toolpath;
        toolpath.layer_height = 0.2;
        toolpath.z_position = (i + 1) * toolpath.layer_height;

        // Create simple perimeter toolpath
        turbo_snail::geometry::Toolpath perimeter;
        perimeter.type = turbo_snail::geometry::ToolpathType::PERIMETER;
        perimeter.extrusion_width = 0.4;
        perimeter.flow_rate = 1.0;
        perimeter.speed = 50.0;

        perimeter.points = {
            {-5.0, -5.0, toolpath.z_position},
            {5.0, -5.0, toolpath.z_position},
            {5.0, 5.0, toolpath.z_position},
            {-5.0, 5.0, toolpath.z_position},
            {-5.0, -5.0, toolpath.z_position}
        };

        toolpath.toolpaths.push_back(perimeter);

        // Create simple infill toolpath
        turbo_snail::geometry::Toolpath infill;
        infill.type = turbo_snail::geometry::ToolpathType::INFILL;
        infill.extrusion_width = 0.4;
        infill.flow_rate = 1.0;
        infill.speed = 80.0;

        // Simple grid infill
        for (double x = -4.0; x <= 4.0; x += 1.0) {
            infill.points.push_back({x, -4.0, toolpath.z_position});
            infill.points.push_back({x, 4.0, toolpath.z_position});
        }

        for (double y = -4.0; y <= 4.0; y += 1.0) {
            infill.points.push_back({-4.0, y, toolpath.z_position});
            infill.points.push_back({4.0, y, toolpath.z_position});
        }

        toolpath.toolpaths.push_back(infill);
        toolpaths.push_back(toolpath);
    }

    return toolpaths;
}