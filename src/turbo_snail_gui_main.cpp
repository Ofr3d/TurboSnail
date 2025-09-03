#include "gui/turbo_snail_gui.hpp"
#include "utils/logging.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    auto& logger = turbo_snail::utils::Logger::instance();
    
    logger.info("🎨 Starting Turbo Snail GUI Application");
    
    try {
        return turbo_snail::gui::TurboSnailApplication::run(argc, argv);
    } catch (const std::exception& e) {
        logger.error("GUI Application failed: " + std::string(e.what()));
        std::cerr << "Error: " << e.what() << std::endl;
        return -1;
    }
}