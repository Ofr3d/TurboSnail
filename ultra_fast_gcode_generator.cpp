// ULTRA-FAST G-code Generator - Replacement for complex generation
#include <fstream>
#include <sstream>
#include <vector>

struct ToolpathSegment {
    std::vector<mako::geometry::Point2D> points;
    bool is_perimeter = true;
    bool is_outer_perimeter = false;
    bool is_infill = false;
    int layer_index = 0;
};

void generate_ultra_fast_gcode(
    const std::vector<ToolpathSegment>& segments,
    const std::string& output_file) {
    
    // Pre-allocate string buffer for maximum performance
    std::ostringstream gcode_buffer;
    gcode_buffer.str().reserve(segments.size() * 50);
    
    // Minimal header
    gcode_buffer << "; MakoSlicer ULTRA-FAST - " << segments.size() << " segments\n";
    gcode_buffer << "G28\nM104 S210\nM140 S60\nM190 S60\nM109 S210\nG92 E0\nG1 Z0.2 F3000\n";
    
    // Ultra-simple segment processing
    double current_e = 0.0;
    for (size_t i = 0; i < segments.size(); ++i) {
        const auto& segment = segments[i];
        if (!segment.points.empty()) {
            current_e += 0.05;
            const auto& point = segment.points.back();
            
            // Use integer arithmetic for speed
            int x_int = static_cast<int>(point.x * 10);
            int y_int = static_cast<int>(point.y * 10);
            int e_int = static_cast<int>(current_e * 100);
            
            gcode_buffer << "G1 X" << (x_int / 10.0) << " Y" << (y_int / 10.0) 
                        << " E" << (e_int / 100.0) << "\n";
        }
    }
    
    // Minimal ending
    gcode_buffer << "G1 E-3 F1800\nM104 S0\nM140 S0\nG28 X Y\nM84\n";
    
    // Single write operation
    std::ofstream gcode_file(output_file);
    gcode_file << gcode_buffer.str();
    gcode_file.close();
}