// Debug test for MultiFormatLoader
#include <iostream>
#include "src/io/multi_format_loader.cpp"

int main() {
    std::cout << "🔍 Debug: Testing MultiFormatLoader with 3DBenchy..." << std::endl;
    
    mako::io::MultiFormatLoader loader;
    auto loaded_model = loader.load_model("tests/3dbenchy.stl");
    
    std::cout << "📂 File: " << loaded_model.filename << std::endl;
    std::cout << "📊 Format: " << static_cast<int>(loaded_model.detected_format) << std::endl;
    std::cout << "🔺 Triangles: " << loaded_model.mesh.triangles.size() << std::endl;
    std::cout << "📍 Vertices: " << loaded_model.mesh.vertices.size() << std::endl;
    
    std::cout << "❌ Errors (" << loaded_model.stats.errors.size() << "):" << std::endl;
    for (const auto& error : loaded_model.stats.errors) {
        std::cout << "   - " << error << std::endl;
    }
    
    std::cout << "⚠️  Warnings (" << loaded_model.stats.warnings.size() << "):" << std::endl;
    for (const auto& warning : loaded_model.stats.warnings) {
        std::cout << "   - " << warning << std::endl;
    }
    
    return 0;
}