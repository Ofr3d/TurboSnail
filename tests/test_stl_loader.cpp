#include <iostream>
#include <string>
#include "io/multi_format_loader.hpp"
#include "utils/logging.hpp"

using namespace turbo_snail;

int main(int argc, char* argv[]) {
    auto& logger = utils::Logger::instance();
    logger.info("=== Turbo Snail STL Loader Test ===");
    
    std::string test_file = "tests/3dbenchy.stl";
    if (argc > 1) {
        test_file = argv[1];
    }
    
    logger.info("Testing file: " + test_file);
    
    io::MultiFormatLoader loader;
    auto model = loader.load_model(test_file);
    
    if (!model.is_valid()) {
        logger.error("Failed to load model:");
        for (const auto& error : model.stats.errors) {
            logger.error("  - " + error);
        }
        return 1;
    }
    
    logger.info("✅ Model loaded successfully!");
    logger.info("Format: " + io::format_utils::format_to_string(model.detected_format));
    logger.info("Triangles: " + std::to_string(model.stats.triangles_loaded));
    logger.info("File size: " + std::to_string(model.stats.file_size_mb) + " MB");
    logger.info("Load time: " + std::to_string(model.stats.loading_time) + " seconds");
    
    if (!model.stats.warnings.empty()) {
        logger.info("Warnings:");
        for (const auto& warning : model.stats.warnings) {
            logger.info("  - " + warning);
        }
    }
    
    // Test mesh properties
    auto bbox = model.mesh.get_bounding_box();
    logger.info("Bounding box: [" + 
        std::to_string(bbox.min_point.x) + ", " + std::to_string(bbox.min_point.y) + ", " + std::to_string(bbox.min_point.z) + "] to [" +
        std::to_string(bbox.max_point.x) + ", " + std::to_string(bbox.max_point.y) + ", " + std::to_string(bbox.max_point.z) + "]");
    
    auto size = bbox.size();
    logger.info("Model size: " + std::to_string(size.x) + " x " + std::to_string(size.y) + " x " + std::to_string(size.z) + " mm");
    
    logger.info("=== Test Complete ===");
    return 0;
}