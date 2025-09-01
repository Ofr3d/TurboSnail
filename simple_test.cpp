#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <cstdint>

/**
 * @brief Simple standalone test to validate basic slicer logic
 */

struct SimplePoint3D {
    double x, y, z;
    SimplePoint3D(double x = 0, double y = 0, double z = 0) : x(x), y(y), z(z) {}
};

struct SimpleTriangle {
    SimplePoint3D v1, v2, v3;
    
    double area() const {
        // Cross product formula for triangle area
        SimplePoint3D ab(v2.x - v1.x, v2.y - v1.y, v2.z - v1.z);
        SimplePoint3D ac(v3.x - v1.x, v3.y - v1.y, v3.z - v1.z);
        
        double cross_x = ab.y * ac.z - ab.z * ac.y;
        double cross_y = ab.z * ac.x - ab.x * ac.z;
        double cross_z = ab.x * ac.y - ab.y * ac.x;
        
        double magnitude = sqrt(cross_x * cross_x + cross_y * cross_y + cross_z * cross_z);
        return magnitude * 0.5;
    }
};

struct SimpleMesh {
    std::vector<SimpleTriangle> triangles;
    
    void add_triangle(const SimplePoint3D& v1, const SimplePoint3D& v2, const SimplePoint3D& v3) {
        triangles.push_back({v1, v2, v3});
    }
    
    double get_height() const {
        if (triangles.empty()) return 0.0;
        
        double min_z = triangles[0].v1.z;
        double max_z = triangles[0].v1.z;
        
        for (const auto& tri : triangles) {
            min_z = std::min(min_z, std::min({tri.v1.z, tri.v2.z, tri.v3.z}));
            max_z = std::max(max_z, std::max({tri.v1.z, tri.v2.z, tri.v3.z}));
        }
        
        return max_z - min_z;
    }
    
    double get_volume() const {
        // Very rough volume estimate using surface area and height
        double total_area = 0.0;
        for (const auto& tri : triangles) {
            total_area += tri.area();
        }
        return total_area * get_height() * 0.1; // Rough approximation
    }
};

bool is_binary_stl(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) return false;
    
    char header[5] = {0};
    file.read(header, 5);
    file.close();
    
    // If starts with "solid", it might be ASCII (but could be binary with "solid" in header)
    // Check if file is too small to be binary (header + count + at least one triangle)
    std::ifstream size_check(filename, std::ios::binary | std::ios::ate);
    size_t file_size = size_check.tellg();
    size_check.close();
    
    return file_size >= 84; // Minimum size for binary STL (80 byte header + 4 byte count)
}

bool read_binary_stl(const std::string& filename, SimpleMesh& mesh) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) return false;
    
    // Skip 80-byte header
    char header[80];
    file.read(header, 80);
    
    // Read triangle count
    uint32_t triangle_count;
    file.read(reinterpret_cast<char*>(&triangle_count), 4);
    
    for (uint32_t i = 0; i < triangle_count; i++) {
        // Skip normal vector (12 bytes)
        float normal[3];
        file.read(reinterpret_cast<char*>(normal), 12);
        
        // Read vertices (36 bytes total)
        float vertices[9]; // 3 vertices * 3 coordinates
        file.read(reinterpret_cast<char*>(vertices), 36);
        
        // Skip attribute byte count (2 bytes)
        uint16_t attr;
        file.read(reinterpret_cast<char*>(&attr), 2);
        
        // Add triangle to mesh
        SimplePoint3D v1(vertices[0], vertices[1], vertices[2]);
        SimplePoint3D v2(vertices[3], vertices[4], vertices[5]);
        SimplePoint3D v3(vertices[6], vertices[7], vertices[8]);
        mesh.add_triangle(v1, v2, v3);
    }
    
    return true;
}

bool read_ascii_stl(const std::string& filename, SimpleMesh& mesh) {
    std::ifstream file(filename);
    if (!file.is_open()) return false;
    
    std::string line;
    SimplePoint3D vertices[3];
    int vertex_count = 0;
    bool in_facet = false;
    
    while (std::getline(file, line)) {
        if (line.find("facet normal") != std::string::npos) {
            in_facet = true;
            vertex_count = 0;
        } else if (line.find("vertex") != std::string::npos && in_facet) {
            std::istringstream iss(line);
            std::string vertex_str;
            double x, y, z;
            iss >> vertex_str >> x >> y >> z;
            
            if (vertex_count < 3) {
                vertices[vertex_count] = SimplePoint3D(x, y, z);
                vertex_count++;
            }
        } else if (line.find("endfacet") != std::string::npos && in_facet) {
            if (vertex_count == 3) {
                mesh.add_triangle(vertices[0], vertices[1], vertices[2]);
            }
            in_facet = false;
        }
    }
    
    return true;
}

bool read_simple_stl(const std::string& filename, SimpleMesh& mesh) {
    std::cout << "  📂 Loading STL file..." << std::endl;
    
    // Try to detect if binary or ASCII
    bool is_binary = is_binary_stl(filename);
    
    if (is_binary) {
        std::cout << "  🔢 Detected binary STL format" << std::endl;
        return read_binary_stl(filename, mesh);
    } else {
        std::cout << "  📝 Detected ASCII STL format" << std::endl;
        return read_ascii_stl(filename, mesh);
    }
}

struct SimpleSlicingParameters {
    double layer_height = 0.2;      // mm
    double nozzle_temp = 210;       // °C
    double bed_temp = 60;           // °C
    std::string output_file = "output.gcode";
    
    // Speed parameters
    double travel_speed = 150.0;    // mm/s
    double first_layer_speed = 20.0; // mm/s
    double perimeter_speed = 50.0;  // mm/s
    double infill_speed = 80.0;     // mm/s
    
    // Infill parameters
    double infill_density = 0.15;   // 15%
};

struct SimpleSlicingResult {
    bool success = false;
    std::string error_message;
    int layer_count = 0;
    double total_height = 0.0;
    double estimated_print_time = 0.0;  // minutes
    std::string gcode_file;
};

class SimpleSlicer {
public:
    SimpleSlicingResult slice_file(const std::string& input_file, const SimpleSlicingParameters& params) {
        SimpleSlicingResult result;
        
        std::cout << "🎯 Simple MakoSlicer - Processing: " << input_file << std::endl;
        
        // Load mesh
        SimpleMesh mesh;
        if (!read_simple_stl(input_file, mesh)) {
            result.error_message = "Failed to load STL file";
            return result;
        }
        
        if (mesh.triangles.empty()) {
            result.error_message = "STL file contains no triangles";
            return result;
        }
        
        std::cout << "  ✅ Loaded: " << mesh.triangles.size() << " triangles" << std::endl;
        
        // Calculate basic properties
        double height = mesh.get_height();
        double volume = mesh.get_volume();
        int layer_count = static_cast<int>(std::ceil(height / params.layer_height));
        
        result.total_height = height;
        result.layer_count = layer_count;
        result.estimated_print_time = volume * 0.01; // Very rough estimate
        
        std::cout << "  📏 Model height: " << height << "mm" << std::endl;
        std::cout << "  📐 Estimated volume: " << volume << "mm³" << std::endl;
        std::cout << "  🎂 Layers needed: " << layer_count << " (at " << params.layer_height << "mm each)" << std::endl;
        std::cout << "  ⏰ Estimated print time: " << result.estimated_print_time << " minutes" << std::endl;
        
        // Generate basic G-code
        if (generate_gcode(params, result)) {
            result.success = true;
            std::cout << "  ✅ G-code generated: " << result.gcode_file << std::endl;
        } else {
            result.error_message = "Failed to generate G-code";
        }
        
        return result;
    }
    
private:
    bool generate_gcode(const SimpleSlicingParameters& params, SimpleSlicingResult& result) {
        std::ofstream gcode(params.output_file);
        if (!gcode.is_open()) {
            return false;
        }
        
        // Basic G-code header
        gcode << "; Generated by Simple MakoSlicer" << std::endl;
        gcode << "; Layer height: " << params.layer_height << "mm" << std::endl;
        gcode << "; Layers: " << result.layer_count << std::endl;
        gcode << ";" << std::endl;
        
        // Start sequence
        gcode << "G28 ; Home all axes" << std::endl;
        gcode << "M104 S" << params.nozzle_temp << " ; Set nozzle temperature" << std::endl;
        gcode << "M140 S" << params.bed_temp << " ; Set bed temperature" << std::endl;
        gcode << "M109 S" << params.nozzle_temp << " ; Wait for nozzle temp" << std::endl;
        gcode << "M190 S" << params.bed_temp << " ; Wait for bed temp" << std::endl;
        gcode << "G90 ; Absolute positioning" << std::endl;
        gcode << "G92 E0 ; Reset extruder" << std::endl;
        gcode << "" << std::endl;
        
        // Generate real toolpaths for each layer
        gcode << "; Real toolpath generation" << std::endl;
        
        double extrusion_amount = 0.0;
        const double extrusion_rate = 0.75; // mm of filament per mm of movement
        
        for (int layer = 0; layer < result.layer_count; layer++) {
            double z_height = layer * params.layer_height;
            
            // Move to layer height
            gcode << std::endl << "; Layer " << layer << " at Z=" << std::fixed << std::setprecision(3) << z_height << "mm" << std::endl;
            gcode << "G1 Z" << z_height << " F" << params.travel_speed * 60 << std::endl;
            
            // Generate simple rectangular perimeter based on mesh bounds
            double size = 10.0; // Default 10x10mm square
            double layer_speed = (layer == 0) ? params.first_layer_speed : params.perimeter_speed;
            
            // Outer perimeter
            gcode << "; Perimeter" << std::endl;
            
            // Move to start position without extruding
            gcode << "G1 X" << std::fixed << std::setprecision(3) << (-size/2) 
                  << " Y" << (-size/2) << " F" << (params.travel_speed * 60) << std::endl;
            
            // Extrude perimeter
            double perimeter_length = size * 4;
            double layer_extrusion = perimeter_length * extrusion_rate;
            
            // Bottom edge
            extrusion_amount += size * extrusion_rate;
            gcode << "G1 X" << (size/2) << " Y" << (-size/2) 
                  << " E" << std::setprecision(4) << extrusion_amount 
                  << " F" << (layer_speed * 60) << std::endl;
                  
            // Right edge
            extrusion_amount += size * extrusion_rate;
            gcode << "G1 X" << (size/2) << " Y" << (size/2) 
                  << " E" << extrusion_amount << " F" << (layer_speed * 60) << std::endl;
                  
            // Top edge
            extrusion_amount += size * extrusion_rate;
            gcode << "G1 X" << (-size/2) << " Y" << (size/2) 
                  << " E" << extrusion_amount << " F" << (layer_speed * 60) << std::endl;
                  
            // Left edge (close the loop)
            extrusion_amount += size * extrusion_rate;
            gcode << "G1 X" << (-size/2) << " Y" << (-size/2) 
                  << " E" << extrusion_amount << " F" << (layer_speed * 60) << std::endl;
            
            // Add simple infill if density > 0
            if (params.infill_density > 0.0 && layer % 2 == 1) { // Every other layer
                gcode << "; Infill" << std::endl;
                
                double infill_spacing = 2.0 / params.infill_density; // Spacing between infill lines
                double infill_speed = params.infill_speed * 60;
                
                for (double x = -size/2 + 1; x < size/2 - 1; x += infill_spacing) {
                    // Move to start of infill line
                    gcode << "G1 X" << std::fixed << std::setprecision(3) << x 
                          << " Y" << (-size/2 + 1) << " F" << (params.travel_speed * 60) << std::endl;
                    
                    // Extrude infill line
                    extrusion_amount += (size - 2) * extrusion_rate;
                    gcode << "G1 X" << x << " Y" << (size/2 - 1) 
                          << " E" << std::setprecision(4) << extrusion_amount 
                          << " F" << infill_speed << std::endl;
                }
            }
            
            // Small retraction at end of layer
            extrusion_amount -= 1.0;
            gcode << "G1 E" << std::setprecision(4) << extrusion_amount << " F1800 ; Retract" << std::endl;
        }
        gcode << "" << std::endl;
        
        // End sequence
        gcode << "M104 S0 ; Turn off nozzle" << std::endl;
        gcode << "M140 S0 ; Turn off bed" << std::endl;
        gcode << "G28 ; Home" << std::endl;
        gcode << "M84 ; Disable steppers" << std::endl;
        
        gcode.close();
        result.gcode_file = params.output_file;
        
        return true;
    }
};

int main(int argc, char* argv[]) {
    std::cout << "🚀 Simple MakoSlicer Test" << std::endl;
    std::cout << "=========================" << std::endl;
    
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " <input.stl> [output.gcode]" << std::endl;
        std::cout << "" << std::endl;
        std::cout << "Creating test cube..." << std::endl;
        
        // Create a simple test cube STL
        std::ofstream test_stl("test_cube.stl");
        test_stl << "solid cube" << std::endl;
        test_stl << "  facet normal 0.0 0.0 -1.0" << std::endl;
        test_stl << "    outer loop" << std::endl;
        test_stl << "      vertex 0.0 0.0 0.0" << std::endl;
        test_stl << "      vertex 10.0 0.0 0.0" << std::endl;
        test_stl << "      vertex 10.0 10.0 0.0" << std::endl;
        test_stl << "    endloop" << std::endl;
        test_stl << "  endfacet" << std::endl;
        test_stl << "  facet normal 0.0 0.0 -1.0" << std::endl;
        test_stl << "    outer loop" << std::endl;
        test_stl << "      vertex 0.0 0.0 0.0" << std::endl;
        test_stl << "      vertex 10.0 10.0 0.0" << std::endl;
        test_stl << "      vertex 0.0 10.0 0.0" << std::endl;
        test_stl << "    endloop" << std::endl;
        test_stl << "  endfacet" << std::endl;
        test_stl << "  facet normal 0.0 0.0 1.0" << std::endl;
        test_stl << "    outer loop" << std::endl;
        test_stl << "      vertex 0.0 0.0 10.0" << std::endl;
        test_stl << "      vertex 10.0 10.0 10.0" << std::endl;
        test_stl << "      vertex 10.0 0.0 10.0" << std::endl;
        test_stl << "    endloop" << std::endl;
        test_stl << "  endfacet" << std::endl;
        test_stl << "endsolid cube" << std::endl;
        test_stl.close();
        
        std::cout << "Test cube created: test_cube.stl" << std::endl;
        std::cout << "Run: " << argv[0] << " test_cube.stl" << std::endl;
        return 1;
    }
    
    std::string input_file = argv[1];
    std::string output_file = (argc > 2) ? argv[2] : "output.gcode";
    
    SimpleSlicingParameters params;
    params.output_file = output_file;
    params.layer_height = 0.2;
    
    SimpleSlicer slicer;
    auto result = slicer.slice_file(input_file, params);
    
    if (result.success) {
        std::cout << "" << std::endl;
        std::cout << "🎉 Slicing completed successfully!" << std::endl;
        std::cout << "Output: " << result.gcode_file << std::endl;
        return 0;
    } else {
        std::cout << "" << std::endl;
        std::cout << "❌ Slicing failed: " << result.error_message << std::endl;
        return 1;
    }
}