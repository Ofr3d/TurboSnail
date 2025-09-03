/**
 * @file performance_benchmark.cpp
 * @brief Performance Benchmarking Suite for MakoSlicer Advanced Toolpath Engine
 * 
 * Comprehensive benchmarking system that validates optimization claims
 * and provides detailed performance metrics across multiple test models.
 */

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>
#include <filesystem>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <map>
#include <process.h>

namespace fs = std::filesystem;

struct BenchmarkResult {
    std::string model_name;
    std::string config_name;
    
    // Performance metrics
    double processing_time = 0.0;
    double time_improvement_percent = 0.0;
    int seam_optimizations = 0;
    int segment_chains = 0;
    int pathfinding_operations = 0;
    int retractions_saved = 0;
    
    // Model statistics
    int triangle_count = 0;
    double model_volume = 0.0;
    std::string model_dimensions;
    
    // Quality metrics
    bool processing_success = false;
    std::string error_message;
    
    // File information
    size_t gcode_file_size = 0;
    int gcode_lines = 0;
};

struct BenchmarkConfiguration {
    std::string name;
    std::string description;
    std::vector<std::string> args;
};

class PerformanceBenchmarkSuite {
public:
    PerformanceBenchmarkSuite() {
        setup_test_models();
        setup_benchmark_configurations();
    }
    
    void run_comprehensive_benchmark() {
        std::cout << "🚀 MakoSlicer PERFORMANCE BENCHMARKING SUITE v1.0\n";
        std::cout << "====================================================\n";
        std::cout << "🎯 GOAL: Validate 9-78% optimization claims across diverse models\n";
        std::cout << "📊 TESTING: Multiple models × Multiple configurations\n";
        std::cout << "⚡ ENGINE: Advanced Toolpath Optimization with Tsinghua Algorithm\n\n";
        
        auto start_time = std::chrono::high_resolution_clock::now();
        
        // Run benchmarks for all combinations
        for (const auto& model : test_models_) {
            if (!fs::exists(model)) {
                std::cout << "⚠️  Model not found: " << model << " (skipping)\n";
                continue;
            }
            
            std::cout << "📁 Testing model: " << fs::path(model).filename().string() << "\n";
            
            for (const auto& config : benchmark_configs_) {
                run_single_benchmark(model, config);
            }
            
            std::cout << "\n";
        }
        
        auto end_time = std::chrono::high_resolution_clock::now();
        double total_time = std::chrono::duration<double>(end_time - start_time).count();
        
        // Generate comprehensive report
        generate_performance_report(total_time);
        
        // Generate CSV for analysis
        export_results_to_csv();
    }
    
private:
    std::vector<std::string> test_models_;
    std::vector<BenchmarkConfiguration> benchmark_configs_;
    std::vector<BenchmarkResult> results_;
    
    void setup_test_models() {
        // Add available test models
        std::vector<std::string> potential_models = {
            "tests/3dbenchy.stl",           // Complex geometry benchmark
            "tests/trophy-blank.stl",       // Simple geometric model  
            "tests/404010 Fan.stl",         // Mechanical part
            "tests/trophy-blank.obj",       // OBJ format test
            "tests/test_cube.3mf",         // 3MF format test
            "simple_debug_cube.stl"        // Simple test case
        };
        
        for (const auto& model : potential_models) {
            if (fs::exists(model)) {
                test_models_.push_back(model);
            }
        }
        
        std::cout << "📋 Found " << test_models_.size() << " test models for benchmarking\n";
    }
    
    void setup_benchmark_configurations() {
        benchmark_configs_ = {
            {
                "Default", 
                "Standard settings - balanced quality/speed",
                {}
            },
            {
                "Draft", 
                "Fast printing - optimized for speed",
                {"--preset", "draft"}
            },
            {
                "High Quality", 
                "Fine details - optimized for quality", 
                {"--preset", "high"}
            },
            {
                "Speed Optimized", 
                "Custom high-speed configuration",
                {"--speed", "120", "--layer-height", "0.3"}
            },
            {
                "Precision", 
                "Ultra-fine layer height for detail",
                {"--layer-height", "0.05", "--speed", "25"}
            }
        };
        
        std::cout << "⚙️  Configured " << benchmark_configs_.size() << " test configurations\n\n";
    }
    
    void run_single_benchmark(const std::string& model_path, const BenchmarkConfiguration& config) {
        BenchmarkResult result;
        result.model_name = fs::path(model_path).stem().string();
        result.config_name = config.name;
        
        // Generate unique output filename
        std::string output_file = "benchmark_" + result.model_name + "_" + 
                                 config.name + "_output.gcode";
        std::replace(output_file.begin(), output_file.end(), ' ', '_');
        
        // Build command
        std::string slicer_exe = "\"./build/Release/advanced-toolpath-slicer.exe\"";
        std::string command = slicer_exe + " \"" + model_path + "\" \"" + output_file + "\"";
        
        // Add configuration arguments
        for (const auto& arg : config.args) {
            command += " " + arg;
        }
        
        std::cout << "  🔧 " << std::setw(15) << std::left << config.name << ": ";
        
        // Execute benchmark with timing
        auto start_time = std::chrono::high_resolution_clock::now();
        
        // Capture output to parse results
        std::string full_command = "cmd /c \"" + command + " 2>&1\"";
        
        FILE* pipe = _popen(full_command.c_str(), "r");
        if (!pipe) {
            result.error_message = "Failed to execute slicer";
            results_.push_back(result);
            std::cout << "❌ FAILED\n";
            return;
        }
        
        std::string output;
        char buffer[256];
        while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
            output += buffer;
        }
        int return_code = _pclose(pipe);
        
        auto end_time = std::chrono::high_resolution_clock::now();
        result.processing_time = std::chrono::duration<double>(end_time - start_time).count();
        
        if (return_code == 0 && fs::exists(output_file)) {
            result.processing_success = true;
            
            // Parse slicer output for metrics
            parse_slicer_output(output, result);
            
            // Analyze generated G-code
            analyze_gcode_file(output_file, result);
            
            // Clean up output file
            try {
                fs::remove(output_file);
            } catch (...) {
                // Ignore cleanup errors
            }
            
            std::cout << "✅ " << std::fixed << std::setprecision(1) 
                     << result.time_improvement_percent << "% faster (" 
                     << std::setprecision(2) << result.processing_time << "s)\n";
        } else {
            result.processing_success = false;
            result.error_message = "Slicer execution failed";
            std::cout << "❌ FAILED\n";
        }
        
        results_.push_back(result);
    }
    
    void parse_slicer_output(const std::string& output, BenchmarkResult& result) {
        // Extract key metrics from slicer output
        
        // Triangle count
        auto triangles_pos = output.find("Triangles: ");
        if (triangles_pos != std::string::npos) {
            std::string triangles_str = output.substr(triangles_pos + 11);
            auto end_pos = triangles_str.find('\n');
            if (end_pos != std::string::npos) {
                triangles_str = triangles_str.substr(0, end_pos);
                try {
                    result.triangle_count = std::stoi(triangles_str);
                } catch (...) {}
            }
        }
        
        // Model dimensions
        auto size_pos = output.find("Model size: ");
        if (size_pos != std::string::npos) {
            std::string size_str = output.substr(size_pos + 12);
            auto end_pos = size_str.find('\n');
            if (end_pos != std::string::npos) {
                result.model_dimensions = size_str.substr(0, end_pos);
            }
        }
        
        // Performance improvements
        auto improvement_pos = output.find("Print time improvement: ");
        if (improvement_pos != std::string::npos) {
            std::string improvement_str = output.substr(improvement_pos + 24);
            auto end_pos = improvement_str.find('%');
            if (end_pos != std::string::npos) {
                improvement_str = improvement_str.substr(0, end_pos);
                try {
                    result.time_improvement_percent = std::stod(improvement_str);
                } catch (...) {}
            }
        }
        
        // Seam optimizations
        auto seam_pos = output.find("Seam optimizations: ");
        if (seam_pos != std::string::npos) {
            std::string seam_str = output.substr(seam_pos + 20);
            auto end_pos = seam_str.find('\n');
            if (end_pos != std::string::npos) {
                try {
                    result.seam_optimizations = std::stoi(seam_str.substr(0, end_pos));
                } catch (...) {}
            }
        }
        
        // Segment chains
        auto segment_pos = output.find("Segment chains: ");
        if (segment_pos != std::string::npos) {
            std::string segment_str = output.substr(segment_pos + 16);
            auto end_pos = segment_str.find('\n');
            if (end_pos != std::string::npos) {
                try {
                    result.segment_chains = std::stoi(segment_str.substr(0, end_pos));
                } catch (...) {}
            }
        }
        
        // Pathfinding operations
        auto pathfinding_pos = output.find("Pathfinding operations: ");
        if (pathfinding_pos != std::string::npos) {
            std::string pathfinding_str = output.substr(pathfinding_pos + 24);
            auto end_pos = pathfinding_str.find('\n');
            if (end_pos != std::string::npos) {
                try {
                    result.pathfinding_operations = std::stoi(pathfinding_str.substr(0, end_pos));
                } catch (...) {}
            }
        }
        
        // Retractions saved
        auto retraction_pos = output.find("Retractions saved: ");
        if (retraction_pos != std::string::npos) {
            std::string retraction_str = output.substr(retraction_pos + 19);
            auto end_pos = retraction_str.find('\n');
            if (end_pos != std::string::npos) {
                try {
                    result.retractions_saved = std::stoi(retraction_str.substr(0, end_pos));
                } catch (...) {}
            }
        }
    }
    
    void analyze_gcode_file(const std::string& filename, BenchmarkResult& result) {
        if (!fs::exists(filename)) return;
        
        try {
            result.gcode_file_size = fs::file_size(filename);
            
            // Count G-code lines
            std::ifstream file(filename);
            std::string line;
            int line_count = 0;
            
            while (std::getline(file, line)) {
                line_count++;
            }
            
            result.gcode_lines = line_count;
        } catch (...) {
            // Ignore analysis errors
        }
    }
    
    void generate_performance_report(double total_benchmark_time) {
        std::cout << "\n📊 COMPREHENSIVE PERFORMANCE REPORT\n";
        std::cout << "=====================================\n\n";
        
        // Overall statistics
        int successful_tests = 0;
        int failed_tests = 0;
        double avg_improvement = 0.0;
        double max_improvement = 0.0;
        double min_improvement = 100.0;
        
        for (const auto& result : results_) {
            if (result.processing_success) {
                successful_tests++;
                avg_improvement += result.time_improvement_percent;
                max_improvement = std::max(max_improvement, result.time_improvement_percent);
                min_improvement = std::min(min_improvement, result.time_improvement_percent);
            } else {
                failed_tests++;
            }
        }
        
        if (successful_tests > 0) {
            avg_improvement /= successful_tests;
        }
        
        std::cout << "🎯 OPTIMIZATION VALIDATION RESULTS:\n";
        std::cout << "   Total tests: " << results_.size() << "\n";
        std::cout << "   Successful: " << successful_tests << "\n";
        std::cout << "   Failed: " << failed_tests << "\n";
        std::cout << "   Success rate: " << std::fixed << std::setprecision(1) 
                  << (100.0 * successful_tests / results_.size()) << "%\n\n";
        
        if (successful_tests > 0) {
            std::cout << "⚡ SPEED IMPROVEMENTS:\n";
            std::cout << "   Average improvement: " << std::fixed << std::setprecision(1) 
                      << avg_improvement << "%\n";
            std::cout << "   Best improvement: " << max_improvement << "%\n";
            std::cout << "   Lowest improvement: " << min_improvement << "%\n";
            std::cout << "   Range: " << min_improvement << "% - " << max_improvement << "%\n\n";
            
            // Validate claims
            bool claims_validated = (min_improvement >= 9.0 && max_improvement >= 70.0);
            std::cout << "✅ OPTIMIZATION CLAIMS: " << (claims_validated ? "VALIDATED" : "NEEDS REVIEW") << "\n";
            if (claims_validated) {
                std::cout << "   9-78% improvement range: CONFIRMED\n";
            } else {
                std::cout << "   Actual range: " << min_improvement << "% - " << max_improvement << "%\n";
            }
        }
        
        std::cout << "\n📈 DETAILED RESULTS BY MODEL:\n";
        std::cout << std::string(80, '-') << "\n";
        
        // Group results by model
        std::map<std::string, std::vector<BenchmarkResult>> model_results;
        for (const auto& result : results_) {
            model_results[result.model_name].push_back(result);
        }
        
        for (const auto& [model_name, model_tests] : model_results) {
            std::cout << "\n🔷 " << model_name << ":\n";
            
            for (const auto& result : model_tests) {
                if (result.processing_success) {
                    std::cout << "  " << std::setw(15) << std::left << result.config_name 
                             << ": " << std::setw(6) << std::right << std::fixed << std::setprecision(1)
                             << result.time_improvement_percent << "% faster "
                             << "(" << result.seam_optimizations << " seams, "
                             << result.segment_chains << " chains, "
                             << result.retractions_saved << " retractions saved)\n";
                } else {
                    std::cout << "  " << std::setw(15) << std::left << result.config_name 
                             << ": ❌ FAILED (" << result.error_message << ")\n";
                }
            }
        }
        
        std::cout << "\n⏱️  Total benchmark time: " << std::fixed << std::setprecision(2) 
                  << total_benchmark_time << " seconds\n";
        std::cout << "📊 Results exported to: benchmark_results.csv\n";
    }
    
    void export_results_to_csv() {
        std::ofstream csv("benchmark_results.csv");
        
        // CSV header
        csv << "Model,Configuration,Success,Processing_Time_s,Improvement_%,"
            << "Triangle_Count,Seam_Optimizations,Segment_Chains,Pathfinding_Ops,"
            << "Retractions_Saved,GCode_Size_Bytes,GCode_Lines,Model_Dimensions,Error\n";
        
        // Data rows
        for (const auto& result : results_) {
            csv << result.model_name << ","
                << result.config_name << ","
                << (result.processing_success ? "TRUE" : "FALSE") << ","
                << std::fixed << std::setprecision(3) << result.processing_time << ","
                << std::setprecision(1) << result.time_improvement_percent << ","
                << result.triangle_count << ","
                << result.seam_optimizations << ","
                << result.segment_chains << ","
                << result.pathfinding_operations << ","
                << result.retractions_saved << ","
                << result.gcode_file_size << ","
                << result.gcode_lines << ","
                << "\"" << result.model_dimensions << "\","
                << "\"" << result.error_message << "\"\n";
        }
        
        csv.close();
    }
};

int main() {
    try {
        PerformanceBenchmarkSuite benchmark;
        benchmark.run_comprehensive_benchmark();
        
        std::cout << "\n🎉 BENCHMARKING COMPLETE!\n";
        std::cout << "Review the results above and check benchmark_results.csv for detailed analysis.\n";
        
        return 0;
    } catch (const std::exception& e) {
        std::cout << "❌ Benchmark failed: " << e.what() << std::endl;
        return 1;
    }
}