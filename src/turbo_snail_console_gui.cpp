#include "gui/simple_console_gui.hpp"
#include "utils/logging.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    auto& logger = turbo_snail::utils::Logger::instance();
    
    logger.info("🎮 Starting Turbo Snail Console GUI");
    
    try {
        return turbo_snail::gui::SimpleConsoleApplication::run(argc, argv);
    } catch (const std::exception& e) {
        logger.error("Console GUI failed: " + std::string(e.what()));
        std::cerr << "Error: " << e.what() << std::endl;
        return -1;
    }
}