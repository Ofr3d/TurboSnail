/**
 * @brief Test the REAL MakoSlicer Engine
 * 
 * This tests our new production-grade slicing algorithms
 * that generate actual toolpaths, not just placeholder moves!
 */

#include "src/core/slicing/real_slicer.hpp"
#include "src/core/geometry/geometry_types.hpp"
#include <iostream>
#include <fstream>
#include <chrono>

using namespace mako::slicing;
using namespace mako::geometry;

// Create a simple test cube mesh
Mesh create_test_cube() {
    Mesh mesh;
    
    // Bottom face (Z=0)
    mesh.triangles.emplace_back(
        Point3D(0, 0, 0), Point3D(10, 0, 0), Point3D(10, 10, 0)
    );
    mesh.triangles.emplace_back(
        Point3D(0, 0, 0), Point3D(10, 10, 0), Point3D(0, 10, 0)
    );
    
    // Top face (Z=10)
    mesh.triangles.emplace_back(
        Point3D(0, 0, 10), Point3D(10, 10, 10), Point3D(10, 0, 10)
    );
    mesh.triangles.emplace_back(
        Point3D(0, 0, 10), Point3D(0, 10, 10), Point3D(10, 10, 10)
    );
    
    // Side faces (simplified - just a few triangles)
    // Front face
    mesh.triangles.emplace_back(
        Point3D(0, 0, 0), Point3D(0, 0, 10), Point3D(10, 0, 10)
    );
    mesh.triangles.emplace_back(
        Point3D(0, 0, 0), Point3D(10, 0, 10), Point3D(10, 0, 0)
    );
    
    return mesh;
}

int main() {
    std::cout << "🚀 Testing MakoSlicer REAL Engine" << std::endl;
    std::cout << "=================================" << std::endl;
    
    // Create test mesh
    std::cout << "📦 Creating test cube mesh..." << std::endl;
    Mesh test_mesh = create_test_cube();
    std::cout << "  ✅ Created mesh with " << test_mesh.triangles.size() << " triangles" << std::endl;
    
    // Set up slicing parameters
    SlicingParameters params;
    params.layer_height = 0.2;
    params.nozzle_diameter = 0.4;
    params.extrusion_width = 0.45;
    params.perimeter_count = 2;
    params.infill_density = 0.15;
    params.infill_pattern = "grid";
    params.perimeter_speed = 50.0;
    params.infill_speed = 80.0;
    params.supports_enabled = true;
    params.use_tsinghua_pathfinding = true;
    params.use_smart_width_distribution = true;
    
    std::cout << "⚙️ Slicing parameters:" << std::endl;
    std::cout << "  🔧 Layer height: " << params.layer_height << "mm" << std::endl;
    std::cout << "  🌀 Perimeters: " << params.perimeter_count << std::endl;
    std::cout << "  🕸️ Infill: " << (params.infill_density * 100) << "%" << std::endl;
    std::cout << "  🏗️ Supports: " << (params.supports_enabled ? "Yes" : "No") << std::endl;
    
    // Create slicer and slice
    std::cout << "\n🎯 Starting REAL slicing process..." << std::endl;
    RealSlicer slicer;
    
    // Set progress callback
    slicer.set_progress_callback([](double progress) {
        int percentage = static_cast<int>(progress * 100);
        std::cout << "  📊 Progress: " << percentage << "%" << std::endl;
    });
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    // Perform the REAL slicing
    SlicingResult result = slicer.slice_mesh(test_mesh, params);
    
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    
    // Display results
    std::cout << "\n📊 SLICING RESULTS:" << std::endl;
    std::cout << "===================" << std::endl;
    
    if (result.success) {
        std::cout << "🎉 SUCCESS! Real slicing completed!" << std::endl;
        std::cout << "  📏 Total height: " << result.get_total_height() << "mm" << std::endl;
        std::cout << "  🎂 Layer count: " << result.get_layer_count() << std::endl;
        std::cout << "  📏 Filament length: " << result.total_filament_length << "mm" << std::endl;
        std::cout << "  ⚖️ Filament weight: " << result.total_filament_weight << "g" << std::endl;
        std::cout << "  ⏰ Estimated print time: " << result.total_print_time << " minutes" << std::endl;
        std::cout << "  ⏱️ Slicing time: " << duration.count() << "ms" << std::endl;
        
        // Analyze toolpaths
        int total_perimeter_segments = 0;
        int total_infill_segments = 0;
        
        for (const auto& layer : result.layers) {
            total_perimeter_segments += static_cast<int>(layer.perimeters.size());
            total_infill_segments += static_cast<int>(layer.infill_lines.size());
        }
        
        std::cout << "\n🛠️ TOOLPATH ANALYSIS:" << std::endl;
        std::cout << "  🌀 Total perimeter segments: " << total_perimeter_segments << std::endl;
        std::cout << "  🕸️ Total infill segments: " << total_infill_segments << std::endl;
        
        // Save G-code
        std::string gcode_filename = "real_slicer_output.gcode";
        std::ofstream gcode_file(gcode_filename);
        gcode_file << result.gcode;
        gcode_file.close();
        
        std::cout << "  📝 G-code saved: " << gcode_filename << std::endl;
        std::cout << "  📊 G-code size: " << result.gcode.size() << " bytes" << std::endl;
        
        std::cout << "\n🏔️ REAL SLICER SUCCESS!" << std::endl;
        std::cout << "This is actual slicing with real toolpaths!" << std::endl;
        
    } else {
        std::cout << "❌ SLICING FAILED!" << std::endl;
        std::cout << "  Error: " << result.error_message << std::endl;
        return 1;
    }
    
    return 0;
}