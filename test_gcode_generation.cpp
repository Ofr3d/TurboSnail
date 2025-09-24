/**
 * @file test_gcode_generation.cpp
 * @brief Simple test for G-code generation functionality
 */

#include "output/gcode_generator.hpp"
#include "engine/geometry/geometry_types.hpp"
#include <iostream>
#include <fstream>

using namespace turbo_snail;

// Create a simple test cube geometry
std::vector<geometry::Polygons> create_test_cube_layers() {
    std::vector<geometry::Polygons> layers;

    // Create a simple 20x20mm square for each layer
    for (int i = 0; i < 10; i++) {
        geometry::Polygons layer;
        geometry::Polygon square;

        // Create a square outline
        square.push_back(geometry::Point2D(10, 10));
        square.push_back(geometry::Point2D(30, 10));
        square.push_back(geometry::Point2D(30, 30));
        square.push_back(geometry::Point2D(10, 30));
        square.push_back(geometry::Point2D(10, 10)); // Close the polygon

        layer.push_back(square);
        layers.push_back(layer);
    }

    return layers;
}

std::vector<double> create_test_layer_heights() {
    std::vector<double> heights;
    for (int i = 0; i < 10; i++) {
        heights.push_back(0.2 + i * 0.2); // 0.2mm layer height
    }
    return heights;
}

int main() {
    std::cout << "Testing TurboSnail G-code Generation...\n";

    try {
        // Create test data
        auto layers = create_test_cube_layers();
        auto heights = create_test_layer_heights();

        // Configure G-code settings
        output::GCodeSettings settings;
        settings.layer_height = 0.2;
        settings.first_layer_height = 0.3;
        settings.nozzle_diameter = 0.4;
        settings.filament_diameter = 1.75;
        settings.extrusion_multiplier = 1.0;
        settings.print_speed = 50.0;
        settings.first_layer_speed = 25.0;
        settings.travel_speed = 100.0;
        settings.infill_speed = 60.0;
        settings.perimeter_speed = 40.0;
        settings.nozzle_temperature = 210;
        settings.bed_temperature = 60;
        settings.first_layer_nozzle_temp = 215;
        settings.first_layer_bed_temp = 65;
        settings.perimeter_count = 2;
        settings.line_width = 0.4;
        settings.retraction_distance = 1.0;
        settings.retraction_speed = 35.0;
        settings.enable_cooling = true;
        settings.fan_speed = 100.0;
        settings.cooling_start_layer = 2;
        settings.infill_density = 0.2;

        // Configure printer profile
        config::PrinterProfile printer_profile;
        printer_profile.name = "Test Printer";
        printer_profile.manufacturer = "Test";
        printer_profile.model = "Test";
        printer_profile.firmware_type = "marlin";
        printer_profile.build_volume_x = 220.0;
        printer_profile.build_volume_y = 220.0;
        printer_profile.build_volume_z = 250.0;
        settings.printer_profile = printer_profile;

        std::cout << "Creating G-code generator...\n";
        output::GCodeGenerator generator;

        std::cout << "Generating G-code...\n";
        auto result = generator.generate_gcode(layers, heights, settings);

        if (result.success) {
            std::cout << "✅ G-code generation successful!\n";
            std::cout << "📊 Statistics:\n";
            std::cout << "   Total lines: " << result.total_lines << "\n";
            std::cout << "   Estimated print time: " << result.estimated_print_time / 60.0 << " minutes\n";
            std::cout << "   Filament used: " << result.filament_used << " mm\n";
            std::cout << "   Generation time: " << result.generation_time << " seconds\n";

            // Save G-code to file
            std::ofstream out_file("test_output.gcode");
            out_file << result.gcode;
            out_file.close();

            std::cout << "💾 G-code saved to test_output.gcode\n";

            // Show first few lines
            std::cout << "\n📋 First 20 lines of generated G-code:\n";
            std::istringstream stream(result.gcode);
            std::string line;
            int line_count = 0;
            while (std::getline(stream, line) && line_count < 20) {
                std::cout << line << "\n";
                line_count++;
            }

        } else {
            std::cout << "❌ G-code generation failed: " << result.error_message << "\n";
            return 1;
        }

    } catch (const std::exception& e) {
        std::cout << "❌ Test failed with exception: " << e.what() << "\n";
        return 1;
    }

    std::cout << "\n✅ Test completed successfully!\n";
    return 0;
}