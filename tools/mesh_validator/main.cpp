#include "../../src/core/geometry/mesh_analyzer.hpp"
#include "../../src/core/io/file_reader.hpp"
#include "../../src/utils/logging.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cout << "Usage: mesh_validator <mesh_file>\n";
        return 1;
    }
    
    std::string filepath = argv[1];
    
    // Read mesh
    auto result = mako::io::FileReaderFactory::read_file(filepath);
    if (!result.success) {
        std::cerr << "Error reading file: " << result.error_message << std::endl;
        return 1;
    }
    
    // Analyze mesh
    auto analysis = mako::geometry::MeshAnalyzer::analyze(result.mesh);
    
    std::cout << "Mesh Analysis Results for: " << filepath << std::endl;
    std::cout << "Triangles: " << result.mesh.triangle_count() << std::endl;
    std::cout << "Manifold: " << (analysis.is_manifold ? "Yes" : "No") << std::endl;
    std::cout << "Watertight: " << (analysis.is_watertight ? "Yes" : "No") << std::endl;
    std::cout << "Volume: " << analysis.volume << " mm³" << std::endl;
    std::cout << "Surface Area: " << analysis.surface_area << " mm²" << std::endl;
    
    return 0;
}