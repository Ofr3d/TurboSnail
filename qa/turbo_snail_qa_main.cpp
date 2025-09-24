/**
 * @file turbo_snail_qa_main.cpp
 * @brief Main entry point for TurboSnail QA framework
 *
 * This is the main executable for the comprehensive QA framework that can be run
 * standalone or integrated into CI/CD pipelines.
 */

#include "integration_qa_runner.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <fstream>
#include <filesystem>
#include <map>

using namespace turbo_snail;
using namespace turbo_snail::qa;

/**
 * @enum CommandLineAction
 * @brief Command line actions
 */
enum class CommandLineAction {
    RUN_QA,           // Run QA suite
    GENERATE_REPORT,  // Generate report from existing results
    CHECK_PRODUCTION_READY,  // Check production readiness
    SHOW_HELP,        // Show help
    SHOW_VERSION      // Show version
};

/**
 * @struct CommandLineArgs
 * @brief Parsed command line arguments
 */
struct CommandLineArgs {
    CommandLineAction action;
    QAExecutionMode mode;
    std::string output_dir;
    std::string report_format;
    std::string baseline_file;
    std::string config_file;
    bool verbose;
    bool fail_on_errors;
    int timeout_minutes;
    
    CommandLineArgs() : action(CommandLineAction::RUN_QA),
                        mode(QAExecutionMode::STANDARD),
                        report_format("html"),
                        verbose(false),
                        fail_on_errors(true),
                        timeout_minutes(60) {}
};

/**
 * @brief Print version information
 */
void print_version() {
    std::cout << "TurboSnail QA Framework v1.0.0\n";
    std::cout << "Production-Grade Quality Assurance for 3D Slicing\n";
    std::cout << "Built with modern C++17 and comprehensive testing\n\n";
}

/**
 * @brief Print help information
 */
void print_help() {
    print_version();
    
    std::cout << "Usage: turbo_snail_qa_runner [OPTIONS] [ACTION]\n\n";
    
    std::cout << "Actions:\n";
    std::cout << "  run                 Run QA suite (default)\n";
    std::cout << "  generate-report     Generate report from existing results\n";
    std::cout << "  check-production    Check production readiness\n";
    std::cout << "  help                Show this help message\n";
    std::cout << "  version             Show version information\n\n";
    
    std::cout << "Options:\n";
    std::cout << "  --mode MODE          QA execution mode (quick|standard|comprehensive)\n";
    std::cout << "                       Default: standard\n";
    std::cout << "  --output-dir DIR     Output directory for reports\n";
    std::cout << "                       Default: qa_output\n";
    std::cout << "  --format FORMAT      Report format (html|json|text)\n";
    std::cout << "                       Default: html\n";
    std::cout << "  --baseline FILE      Performance baseline file\n";
    std::cout << "  --config FILE        Configuration file\n";
    std::cout << "  --timeout MINUTES    Maximum execution time\n";
    std::cout << "                       Default: 60\n";
    std::cout << "  --verbose            Enable verbose logging\n";
    std::cout << "  --no-fail            Don't fail on errors\n";
    std::cout << "  --help               Show this help message\n";
    std::cout << "  --version            Show version information\n\n";
    
    std::cout << "Execution Modes:\n";
    std::cout << "  quick               Fast validation for CI/CD (1-2 minutes)\n";
    std::cout << "  standard             Standard validation for releases (5-10 minutes)\n";
    std::cout << "  comprehensive        Full validation for major releases (15-30 minutes)\n\n";
    
    std::cout << "Examples:\n";
    std::cout << "  turbo_snail_qa_runner                            # Run standard QA\n";
    std::cout << "  turbo_snail_qa_runner --mode quick               # Run quick QA\n";
    std::cout << "  turbo_snail_qa_runner --mode comprehensive        # Run comprehensive QA\n";
    std::cout << "  turbo_snail_qa_runner --output-dir reports        # Custom output directory\n";
    std::cout << "  turbo_snail_qa_runner --format json               # JSON report format\n";
    std::cout << "  turbo_snail_qa_runner --baseline baseline.json   # Use performance baseline\n";
    std::cout << "  turbo_snail_qa_runner check-production           # Check production readiness\n";
    std::cout << "  turbo_snail_qa_runner help                      # Show help\n\n";
    
    std::cout << "Exit Codes:\n";
    std::cout << "  0                   Success\n";
    std::cout << "  1                   General error\n";
    std::cout << "  2                   Configuration error\n";
    std::cout << "  3                   QA validation failed\n";
    std::cout << "  4                   Timeout\n";
    std::cout << "  5                   Production readiness not met\n";
}

/**
 * @brief Parse command line arguments
 */
CommandLineArgs parse_arguments(int argc, char* argv[]) {
    CommandLineArgs args;
    
    if (argc == 1) {
        return args; // Use defaults
    }
    
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        // Action parsing
        if (arg == "run") {
            args.action = CommandLineAction::RUN_QA;
        } else if (arg == "generate-report") {
            args.action = CommandLineAction::GENERATE_REPORT;
        } else if (arg == "check-production") {
            args.action = CommandLineAction::CHECK_PRODUCTION_READY;
        } else if (arg == "help") {
            args.action = CommandLineAction::SHOW_HELP;
        } else if (arg == "version") {
            args.action = CommandLineAction::SHOW_VERSION;
        }
        // Option parsing
        else if (arg == "--mode" && i + 1 < argc) {
            std::string mode = argv[++i];
            if (mode == "quick") {
                args.mode = QAExecutionMode::QUICK;
            } else if (mode == "standard") {
                args.mode = QAExecutionMode::STANDARD;
            } else if (mode == "comprehensive") {
                args.mode = QAExecutionMode::COMPREHENSIVE;
            }
        } else if (arg == "--output-dir" && i + 1 < argc) {
            args.output_dir = argv[++i];
        } else if (arg == "--format" && i + 1 < argc) {
            args.report_format = argv[++i];
        } else if (arg == "--baseline" && i + 1 < argc) {
            args.baseline_file = argv[++i];
        } else if (arg == "--config" && i + 1 < argc) {
            args.config_file = argv[++i];
        } else if (arg == "--timeout" && i + 1 < argc) {
            args.timeout_minutes = std::stoi(argv[++i]);
        } else if (arg == "--verbose") {
            args.verbose = true;
        } else if (arg == "--no-fail") {
            args.fail_on_errors = false;
        } else if (arg == "--help") {
            args.action = CommandLineAction::SHOW_HELP;
        } else if (arg == "--version") {
            args.action = CommandLineAction::SHOW_VERSION;
        } else {
            std::cerr << "Warning: Unknown option '" << arg << "' -- use --help for usage\n";
        }
    }
    
    return args;
}

/**
 * @brief Load configuration from file
 */
QAConfiguration load_configuration(const std::string& config_file) {
    QAConfiguration config;
    
    if (config_file.empty() || !std::filesystem::exists(config_file)) {
        return config; // Return defaults
    }
    
    try {
        std::ifstream file(config_file);
        // Parse JSON configuration (simplified for now)
        // In a real implementation, use a JSON library
        std::cout << "Loading configuration from: " << config_file << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Warning: Failed to load configuration: " << e.what() << std::endl;
    }
    
    return config;
}

/**
 * @brief Run QA suite based on command line arguments
 */
bool run_qa_suite(const CommandLineArgs& args) {
    auto& logger = utils::Logger::instance();
    
    if (args.verbose) {
        logger.set_level(utils::LogLevel::DEBUG);
    } else {
        logger.set_level(utils::LogLevel::INFO);
    }
    
    logger.info("🚀 Starting TurboSnail QA Framework");
    logger.info("📋 Execution Mode: " + std::to_string(static_cast<int>(args.mode)));
    
    // Create output directory
    if (args.output_dir.empty()) {
        std::filesystem::create_directories("qa_output");
    } else {
        std::filesystem::create_directories(args.output_dir);
    }
    
    // Load configuration
    QAConfiguration config = load_configuration(args.config_file);
    config.mode = args.mode;
    config.output_directory = args.output_dir.empty() ? "qa_output" : args.output_dir;
    config.baseline_directory = args.baseline_file.empty() ? "baselines" : 
                                std::filesystem::path(args.baseline_file).parent_path().string();
    config.generate_html_report = (args.report_format == "html");
    config.generate_json_report = (args.report_format == "json");
    config.fail_on_errors = args.fail_on_errors;
    config.max_execution_time_minutes = args.timeout_minutes;
    
    // Create and run QA runner
    try {
        auto qa_runner = create_integration_qa_runner(config);
        auto result = qa_runner->run_complete_qa_suite(config);
        
        // Log results
        if (result.success) {
            logger.info("✅ QA Suite completed successfully");
        } else {
            logger.error("❌ QA Suite failed");
            
            if (!result.errors.empty()) {
                logger.error("Errors:");
                for (const auto& error : result.errors) {
                    logger.error("  • " + error);
                }
            }
        }
        
        // Print summary
        std::cout << "\n=== QA EXECUTION SUMMARY ===\n";
        std::cout << "Status: " << (result.success ? "✅ PASSED" : "❌ FAILED") << "\n";
        std::cout << "Execution Time: " << result.total_execution_time.count() << " seconds\n";
        std::cout << "Timestamp: " << std::chrono::system_clock::to_time_t(result.execution_timestamp) << "\n";
        
        if (!result.errors.empty()) {
            std::cout << "Errors (" << result.errors.size() << "):\n";
            for (const auto& error : result.errors) {
                std::cout << "  • " << error << "\n";
            }
        }
        
        if (!result.warnings.empty()) {
            std::cout << "Warnings (" << result.warnings.size() << "):\n";
            for (const auto& warning : result.warnings) {
                std::cout << "  • " << warning << "\n";
            }
        }
        
        // Check production readiness
        bool production_ready = qa_runner->is_production_ready();
        std::cout << "Production Ready: " << (production_ready ? "✅ YES" : "❌ NO") << "\n";
        
        if (!production_ready) {
            auto blocking_issues = qa_runner->get_blocking_issues();
            if (!blocking_issues.empty()) {
                std::cout << "Blocking Issues:\n";
                for (const auto& issue : blocking_issues) {
                    std::cout << "  • " << issue << "\n";
                }
            }
        }
        
        std::cout << "Quality Score: " << static_cast<int>(qa_runner->get_quality_score() * 100) << "%\n";
        std::cout << "========================\n\n";
        
        return result.success;
        
    } catch (const std::exception& e) {
        logger.error("💥 QA execution failed: " + std::string(e.what()));
        return false;
    }
}

/**
 * @brief Generate report from existing results
 */
bool generate_report(const CommandLineArgs& args) {
    std::cout << "📊 Generating QA report from existing results...\n";
    
    // This would load existing QA results and generate reports
    // For now, just simulate the functionality
    std::cout << "Report generation would use files in: " << 
              (args.output_dir.empty() ? "qa_output" : args.output_dir) << std::endl;
    
    return true;
}

/**
 * @brief Check production readiness
 */
bool check_production_readiness(const CommandLineArgs& args) {
    std::cout << "🏭 Checking production readiness...\n";
    
    QAConfiguration config;
    config.mode = QAExecutionMode::STANDARD;
    config.output_directory = args.output_dir.empty() ? "qa_output" : args.output_dir;
    
    try {
        auto qa_runner = create_integration_qa_runner(config);
        auto result = qa_runner->run_complete_qa_suite(config);
        
        bool production_ready = qa_runner->is_production_ready();
        double quality_score = qa_runner->get_quality_score();
        
        // Output JSON status for CI/CD integration
        std::cout << "\n{\n";
        std::cout << "  \"production_ready\": " << (production_ready ? "true" : "false") << ",\n";
        std::cout << "  \"quality_score\": " << quality_score << ",\n";
        std::cout << "  \"qa_success\": " << (result.success ? "true" : "false") << ",\n";
        
        if (!production_ready) {
            auto blocking_issues = qa_runner->get_blocking_issues();
            std::cout << "  \"blocking_issues\": [\n";
            for (size_t i = 0; i < blocking_issues.size(); ++i) {
                if (i > 0) std::cout << ",\n";
                std::cout << "    \"" << blocking_issues[i] << "\"";
            }
            std::cout << "  \n";\n";
        } else {
            std::cout << "  \"blocking_issues\": []\n";
        }
        
        std::cout << "}\n";
        
        return production_ready;
        
    } catch (const std::exception& e) {
        std::cerr << "💥 Production readiness check failed: " << e.what() << std::endl;
        return false;
    }
}

/**
 * @brief Main entry point
 */
int main(int argc, char* argv[]) {
    // Parse command line arguments
    auto args = parse_arguments(argc, argv);
    
    // Handle immediate actions
    switch (args.action) {
        case CommandLineAction::SHOW_HELP:
            print_help();
            return 0;
            
        case CommandLineAction::SHOW_VERSION:
            print_version();
            return 0;
            
        case CommandLineAction::RUN_QA:
            return run_qa_suite(args) ? 0 : 3;
            
        case CommandLineAction::GENERATE_REPORT:
            return generate_report(args) ? 0 : 1;
            
        case CommandLineAction::CHECK_PRODUCTION_READY:
            return check_production_readiness(args) ? 0 : 5;
    }
    
    return 0;
}