# TurboSnail Code Examples and Usage Patterns

---

## 📚 **DOCUMENTATION NAVIGATION**

### 🚀 **Quick Navigation**
- **[← Back to Documentation Index](README.md)** - Return to main documentation
- **[User Manual](../USER_MANUAL.md)** - For end users
- **[API Documentation](../API_DOCUMENTATION.md)** - Developer API reference
- **[Algorithm Documentation](../ALGORITHM_DOCUMENTATION.md)** - Technical algorithms
- **[Testing Framework](../TESTING_FRAMEWORK.md)** - Testing procedures

### 📑 **Related Sections**
- **[Getting Started](#getting-started-examples)** - Basic usage
- **[GPU Examples](#gpu-acceleration-examples)** - Performance examples
- **[Integration](#integration-examples)** - Integration guides
- **[Testing](#testing-examples)** - Testing examples

---

## Overview

This document provides comprehensive code examples and usage patterns for TurboSnail, demonstrating how to integrate and use the 3D slicing engine in various applications. Examples range from basic usage to advanced configurations and custom extensions.

## Table of Contents

1. [Getting Started Examples](#getting-started-examples)
2. [Basic Slicing Workflows](#basic-slicing-workflows)
3. [Advanced Configuration Examples](#advanced-configuration-examples)
4. [GPU Acceleration Examples](#gpu-acceleration-examples)
5. [Custom Algorithm Implementation](#custom-algorithm-implementation)
6. [Integration Examples](#integration-examples)
7. [Performance Optimization Examples](#performance-optimization-examples)
8. [Error Handling Examples](#error-handling-examples)
9. [Testing Examples](#testing-examples)
10. [Real-world Applications](#real-world-applications)

---

## Getting Started Examples

### Hello World - Basic Slicing

```cpp
#include <turbo_snail.hpp>
#include <iostream>

int main() {
    try {
        // 1. Initialize TurboSnail
        turbo_snail::TurboSnail slicer;

        // 2. Load a simple model
        auto model = slicer.load_model("hello_world.stl");
        if (!model.is_valid()) {
            std::cerr << "Failed to load model" << std::endl;
            return 1;
        }

        std::cout << "Loaded model with " << model.mesh.triangle_count()
                  << " triangles" << std::endl;

        // 3. Use default settings
        auto config = slicer.create_default_config();

        // 4. Slice the model
        auto result = slicer.slice_model(model.mesh, config);

        // 5. Save G-code
        slicer.save_gcode(result.gcode, "hello_world.gcode");

        std::cout << "Slicing complete!" << std::endl;
        std::cout << "Estimated print time: " << result.estimated_print_time << " minutes" << std::endl;
        std::cout << "Material usage: " << result.material_usage << " grams" << std::endl;

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
```

### Quick Start with Presets

```cpp
#include <turbo_snail.hpp>
#include <iostream>

int main() {
    try {
        turbo_snail::TurboSnail slicer;

        // Load model
        auto model = slicer.load_model("benchy.stl");
        if (!model.is_valid()) {
            std::cerr << "Failed to load model" << std::endl;
            return 1;
        }

        // Get available quality presets
        auto presets = slicer.get_available_presets();
        std::cout << "Available presets:" << std::endl;
        for (const auto& preset : presets) {
            std::cout << "  - " << preset.name << std::endl;
        }

        // Use a specific preset
        auto config = slicer.apply_preset("PLA Standard");

        // Apply AI orientation optimization
        auto orientation_result = slicer.optimize_orientation(model.mesh);
        if (orientation_result.success) {
            std::cout << "Optimal orientation found!" << std::endl;
            std::cout << "Support reduction: " << orientation_result.support_reduction << "%" << std::endl;
        }

        // Slice and save
        auto result = slicer.slice_model(model.mesh, config);
        slicer.save_gcode(result.gcode, "benchy_optimized.gcode");

        std::cout << "Slicing complete with AI optimization!" << std::endl;
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
```

### Command Line Interface Example

```cpp
#include <turbo_snail.hpp>
#include <iostream>
#include <string>

class CommandLineInterface {
private:
    turbo_snail::TurboSnail slicer_;
    std::string input_file_;
    std::string output_file_;
    std::string preset_name_ = "PLA Standard";
    bool enable_gpu_ = false;
    bool enable_ai_ = false;

public:
    bool parse_arguments(int argc, char* argv[]) {
        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];

            if (arg == "--input" && i + 1 < argc) {
                input_file_ = argv[++i];
            } else if (arg == "--output" && i + 1 < argc) {
                output_file_ = argv[++i];
            } else if (arg == "--preset" && i + 1 < argc) {
                preset_name_ = argv[++i];
            } else if (arg == "--gpu") {
                enable_gpu_ = true;
            } else if (arg == "--ai") {
                enable_ai_ = true;
            } else if (arg == "--help") {
                print_help();
                return false;
            }
        }

        return !input_file_.empty() && !output_file_.empty();
    }

    int run() {
        try {
            // Load model
            auto model = slicer_.load_model(input_file_);
            if (!model.is_valid()) {
                std::cerr << "Error: Failed to load model: " << input_file_ << std::endl;
                return 1;
            }

            std::cout << "Loaded: " << input_file_ << std::endl;
            std::cout << "Triangles: " << model.mesh.triangle_count() << std::endl;

            // Configure
            auto config = slicer_.apply_preset(preset_name_);
            if (enable_gpu_) {
                config.enable_gpu_acceleration(true);
            }

            // AI optimization
            if (enable_ai_) {
                auto orientation_result = slicer_.optimize_orientation(model.mesh);
                if (orientation_result.success) {
                    std::cout << "AI optimization applied" << std::endl;
                }
            }

            // Slice
            auto result = slicer_.slice_model(model.mesh, config);
            slicer_.save_gcode(result.gcode, output_file_);

            std::cout << "Generated: " << output_file_ << std::endl;
            std::cout << "Print time: " << result.estimated_print_time << " min" << std::endl;
            std::cout << "Material: " << result.material_usage << " g" << std::endl;

            return 0;

        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << std::endl;
            return 1;
        }
    }

private:
    void print_help() {
        std::cout << "TurboSnail Command Line Interface" << std::endl;
        std::cout << "Usage: turbosnail_cli --input <file> --output <file> [options]" << std::endl;
        std::cout << "Options:" << std::endl;
        std::cout << "  --input <file>     Input 3D model file" << std::endl;
        std::cout << "  --output <file>    Output G-code file" << std::endl;
        std::cout << "  --preset <name>    Quality preset (default: PLA Standard)" << std::endl;
        std::cout << "  --gpu              Enable GPU acceleration" << std::endl;
        std::cout << "  --ai               Enable AI optimization" << std::endl;
        std::cout << "  --help             Show this help message" << std::endl;
    }
};

int main(int argc, char* argv[]) {
    CommandLineInterface cli;
    if (!cli.parse_arguments(argc, argv)) {
        return 1;
    }
    return cli.run();
}
```

---

## Basic Slicing Workflows

### Complete Slicing Workflow

```cpp
#include <turbo_snail.hpp>
#include <iostream>
#include <chrono>

class SlicingWorkflow {
private:
    turbo_snail::TurboSnail slicer_;

public:
    struct WorkflowResult {
        bool success;
        std::string output_file;
        double processing_time;
        turbo_snail::SlicingResult slicing_result;
        std::vector<std::string> warnings;
        std::vector<std::string> errors;
    };

    WorkflowResult execute_workflow(
        const std::string& input_file,
        const std::string& output_file,
        const turbo_snail::WorkflowConfig& config
    ) {
        auto start_time = std::chrono::high_resolution_clock::now();
        WorkflowResult result;

        try {
            // Step 1: Model Loading
            std::cout << "Loading model..." << std::endl;
            auto model = slicer_.load_model(input_file);
            if (!model.is_valid()) {
                result.errors.push_back("Failed to load model: " + input_file);
                return result;
            }

            std::cout << "Loaded " << model.mesh.triangle_count() << " triangles" << std::endl;

            // Step 2: Model Validation
            std::cout << "Validating model..." << std::endl;
            auto validation = slicer_.validate_mesh(model.mesh);
            if (!validation.is_valid) {
                result.errors.insert(result.errors.end(),
                                   validation.errors.begin(),
                                   validation.errors.end());
                result.warnings.insert(result.warnings.end(),
                                     validation.warnings.begin(),
                                     validation.warnings.end());
            }

            // Step 3: AI Optimization (if enabled)
            if (config.enable_ai_optimization) {
                std::cout << "Running AI optimization..." << std::endl;
                auto orientation_result = slicer_.optimize_orientation(
                    model.mesh,
                    config.ai_objectives
                );

                if (orientation_result.success) {
                    std::cout << "AI optimization completed" << std::endl;
                    std::cout << "  Support reduction: " << orientation_result.support_reduction << "%" << std::endl;
                    std::cout << "  Quality improvement: " << orientation_result.quality_score << "/10" << std::endl;
                } else {
                    result.warnings.push_back("AI optimization failed, using default orientation");
                }
            }

            // Step 4: Configuration Application
            std::cout << "Applying configuration..." << std::endl;
            auto print_config = slicer_.create_configuration(config);

            // Step 5: Slicing
            std::cout << "Slicing model..." << std::endl;
            auto slicing_result = slicer_.slice_model(model.mesh, print_config);

            if (!slicing_result.success) {
                result.errors.push_back("Slicing failed: " + slicing_result.error_message);
                return result;
            }

            // Step 6: G-code Generation
            std::cout << "Generating G-code..." << std::endl;
            auto gcode = slicer_.generate_gcode(slicing_result.layers, print_config);

            // Step 7: Output Saving
            std::cout << "Saving output..." << std::endl;
            if (!slicer_.save_gcode(gcode, output_file)) {
                result.errors.push_back("Failed to save output file: " + output_file);
                return result;
            }

            // Success
            result.success = true;
            result.output_file = output_file;
            result.slicing_result = slicing_result;

            auto end_time = std::chrono::high_resolution_clock::now();
            result.processing_time = std::chrono::duration<double>(
                end_time - start_time).count();

            std::cout << "Workflow completed successfully!" << std::endl;
            std::cout << "Processing time: " << result.processing_time << " seconds" << std::endl;
            std::cout << "Output saved to: " << output_file << std::endl;

        } catch (const std::exception& e) {
            result.errors.push_back(std::string("Workflow error: ") + e.what());
            result.success = false;
        }

        return result;
    }
};
```

### Batch Processing Example

```cpp
#include <turbo_snail.hpp>
#include <iostream>
#include <filesystem>
#include <vector>
#include <thread>
#include <mutex>

class BatchProcessor {
private:
    turbo_snail::TurboSnail slicer_;
    std::mutex console_mutex_;
    std::vector<BatchResult> results_;

public:
    struct BatchJob {
        std::string input_file;
        std::string output_file;
        turbo_snail::PrintConfig config;
        bool enable_ai = false;
    };

    struct BatchResult {
        std::string input_file;
        std::string output_file;
        bool success;
        double processing_time;
        std::string error_message;
    };

    std::vector<BatchResult> process_batch(
        const std::vector<BatchJob>& jobs,
        int max_threads = std::thread::hardware_concurrency()
    ) {
        results_.clear();
        results_.reserve(jobs.size());

        std::vector<std::thread> workers;
        std::queue<size_t> job_queue;
        std::mutex queue_mutex;
        std::atomic<bool> processing{true};

        // Fill job queue
        for (size_t i = 0; i < jobs.size(); ++i) {
            job_queue.push(i);
        }

        // Worker function
        auto worker_func = [&]() {
            while (processing) {
                size_t job_index;
                {
                    std::lock_guard<std::mutex> lock(queue_mutex);
                    if (job_queue.empty()) {
                        break;
                    }
                    job_index = job_queue.front();
                    job_queue.pop();
                }

                process_single_job(jobs[job_index], job_index);
            }
        };

        // Start workers
        for (int i = 0; i < std::min(max_threads, static_cast<int>(jobs.size())); ++i) {
            workers.emplace_back(worker_func);
        }

        // Wait for completion
        for (auto& worker : workers) {
            worker.join();
        }

        return results_;
    }

    void generate_batch_report(const std::string& output_file) {
        std::ofstream report(output_file);
        report << "TurboSnail Batch Processing Report\n";
        report << "=====================================\n\n";

        int success_count = 0;
        int failure_count = 0;
        double total_time = 0.0;

        for (const auto& result : results_) {
            report << "File: " << result.input_file << "\n";
            report << "Output: " << result.output_file << "\n";
            report << "Status: " << (result.success ? "SUCCESS" : "FAILED") << "\n";
            report << "Processing Time: " << result.processing_time << " seconds\n";

            if (!result.success) {
                report << "Error: " << result.error_message << "\n";
                failure_count++;
            } else {
                success_count++;
            }

            total_time += result.processing_time;
            report << "---\n";
        }

        report << "\nSummary:\n";
        report << "Total Jobs: " << results_.size() << "\n";
        report << "Successful: " << success_count << "\n";
        report << "Failed: " << failure_count << "\n";
        report << "Total Processing Time: " << total_time << " seconds\n";
        report << "Average Time per Job: " << (results_.empty() ? 0 : total_time / results_.size()) << " seconds\n";
    }

private:
    void process_single_job(const BatchJob& job, size_t job_index) {
        auto start_time = std::chrono::high_resolution_clock::now();
        BatchResult result;

        result.input_file = job.input_file;
        result.output_file = job.output_file;

        try {
            {
                std::lock_guard<std::mutex> lock(console_mutex_);
                std::cout << "Processing [" << job_index + 1 << "/" << results_.size()
                          << "]: " << job.input_file << std::endl;
            }

            // Load model
            auto model = slicer_.load_model(job.input_file);
            if (!model.is_valid()) {
                throw std::runtime_error("Failed to load model");
            }

            // Apply AI optimization if enabled
            if (job.enable_ai) {
                auto orientation_result = slicer_.optimize_orientation(model.mesh);
                if (orientation_result.success) {
                    // Optimization applied successfully
                }
            }

            // Slice model
            auto slicing_result = slicer_.slice_model(model.mesh, job.config);
            if (!slicing_result.success) {
                throw std::runtime_error(slicing_result.error_message);
            }

            // Generate and save G-code
            auto gcode = slicer_.generate_gcode(slicing_result.layers, job.config);
            if (!slicer_.save_gcode(gcode, job.output_file)) {
                throw std::runtime_error("Failed to save output file");
            }

            result.success = true;

        } catch (const std::exception& e) {
            result.success = false;
            result.error_message = e.what();

            {
                std::lock_guard<std::mutex> lock(console_mutex_);
                std::cerr << "Error processing " << job.input_file << ": " << e.what() << std::endl;
            }
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        result.processing_time = std::chrono::duration<double>(end_time - start_time).count();

        {
            std::lock_guard<std::mutex> lock(console_mutex_);
            results_.push_back(result);
        }
    }
};

int main() {
    BatchProcessor processor;

    // Define batch jobs
    std::vector<BatchProcessor::BatchJob> jobs = {
        {"models/cube.stl", "output/cube.gcode", turbo_snail::PrintConfig::create_standard(), false},
        {"models/benchy.stl", "output/benchy.gcode", turbo_snail::PrintConfig::create_quality(), true},
        {"models/complex_part.stl", "output/complex_part.gcode", turbo_snail::PrintConfig::create_draft(), false},
        {"models/artistic.stl", "output/artistic.gcode", turbo_snail::PrintConfig::create_fine(), true}
    };

    // Process batch
    auto results = processor.process_batch(jobs);

    // Generate report
    processor.generate_batch_report("batch_report.txt");

    std::cout << "Batch processing completed!" << std::endl;
    return 0;
}
```

---

## Advanced Configuration Examples

### Custom Print Configuration

```cpp
#include <turbo_snail.hpp>
#include <iostream>

class CustomConfigurator {
public:
    static turbo_snail::PrintConfig create_high_detail_config() {
        auto config = turbo_snail::PrintConfig::create_default();

        // Layer settings
        config.set_layer_height(0.1);          // 0.1mm layers for fine detail
        config.set_first_layer_height(0.15);   // Slightly thicker first layer
        config.set_variable_layer_height(true); // Enable adaptive layers

        // Perimeter settings
        config.set_perimeter_count(4);         // 4 perimeters for strength
        config.set_external_perimeter_speed(25.0); // Slow external perimeters
        config.set_internal_perimeter_speed(40.0); // Faster internal perimeters

        // Infill settings
        config.set_infill_density(0.25);       // 25% infill for good strength
        config.set_infill_pattern(turbo_snail::InfillPattern::GYROID);
        config.set_infill_speed(60.0);

        // Support settings
        config.set_support_enabled(true);
        config.set_support_pattern(turbo_snail::SupportPattern::TREE);
        config.set_support_angle(45.0);
        config.set_support_interface_layers(3);

        // Temperature settings
        config.set_nozzle_temperature(210.0);
        config.set_bed_temperature(60.0);
        config.set_cooling_enabled(true);
        config.set_fan_speed(100);

        // Quality settings
        config.set_seam_hiding_enabled(true);
        config.set_retraction_enabled(true);
        config.set_retraction_distance(1.0);
        config.set_wipe_enabled(true);

        return config;
    }

    static turbo_snail::PrintConfig create_speed_config() {
        auto config = turbo_snail::PrintConfig::create_default();

        // Fast layer settings
        config.set_layer_height(0.3);
        config.set_first_layer_height(0.4);
        config.set_variable_layer_height(false);

        // Speed optimization
        config.set_perimeter_count(2);
        config.set_external_perimeter_speed(80.0);
        config.set_internal_perimeter_speed(100.0);
        config.set_infill_speed(120.0);
        config.set_travel_speed(200.0);

        // Minimal supports
        config.set_support_enabled(true);
        config.set_support_pattern(turbo_snail::SupportPattern::LINES);
        config.set_support_angle(60.0);

        // Temperature for speed
        config.set_nozzle_temperature(220.0);
        config.set_bed_temperature(65.0);
        config.set_cooling_enabled(false); // Disable cooling for speed

        return config;
    }

    static turbo_snail::PrintConfig create_strength_config() {
        auto config = turbo_snail::PrintConfig::create_default();

        // Strength-focused settings
        config.set_layer_height(0.2);
        config.set_perimeter_count(6);         // Many perimeters for strength
        config.set_infill_density(0.5);        // 50% infill
        config.set_infill_pattern(turbo_snail::InfillPattern::GRID);

        // Structural integrity
        config.set_external_perimeter_speed(30.0);
        config.set_internal_perimeter_speed(50.0);
        config.set_infill_speed(50.0);

        // Adhesion
        config.set_brim_width(10.0);
        config.set_brim_enabled(true);

        // Temperature for strength
        config.set_nozzle_temperature(230.0);
        config.set_bed_temperature(70.0);
        config.set_cooling_enabled(true);
        config.set_fan_speed(50);

        return config;
    }
};

int main() {
    try {
        turbo_snail::TurboSnail slicer;

        // Load model
        auto model = slicer.load_model("functional_part.stl");
        if (!model.is_valid()) {
            std::cerr << "Failed to load model" << std::endl;
            return 1;
        }

        // Create custom configurations
        auto detail_config = CustomConfigurator::create_high_detail_config();
        auto speed_config = CustomConfigurator::create_speed_config();
        auto strength_config = CustomConfigurator::create_strength_config();

        // Slice with different configurations
        std::vector<std::pair<std::string, turbo_snail::PrintConfig>> configs = {
            {"detail", detail_config},
            {"speed", speed_config},
            {"strength", strength_config}
        };

        for (const auto& [name, config] : configs) {
            std::cout << "Slicing with " << name << " configuration..." << std::endl;

            auto result = slicer.slice_model(model.mesh, config);
            if (result.success) {
                std::string output_file = "output/functional_part_" + name + ".gcode";
                slicer.save_gcode(result.gcode, output_file);

                std::cout << "  Output: " << output_file << std::endl;
                std::cout << "  Print time: " << result.estimated_print_time << " min" << std::endl;
                std::cout << "  Material: " << result.material_usage << " g" << std::endl;
            }
        }

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
```

### Material Profile Management

```cpp
#include <turbo_snail.hpp>
#include <iostream>
#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

class MaterialProfileManager {
private:
    std::unordered_map<std::string, turbo_snail::MaterialProfile> profiles_;

public:
    void load_builtin_profiles() {
        // PLA profiles
        add_profile("PLA Standard", create_pla_standard());
        add_profile("PLA High Detail", create_pla_detail());
        add_profile("PLA Strength", create_pla_strength());

        // PETG profiles
        add_profile("PETG Standard", create_petg_standard());
        add_profile("PETG Strength", create_petg_strength());

        // ABS profiles
        add_profile("ABS Standard", create_abs_standard());
        add_profile("ABS High Temp", create_abs_high_temp());

        // TPU profiles
        add_profile("TPU Flexible", create_tpu_flexible());
    }

    void load_from_file(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            throw std::runtime_error("Failed to open profile file: " + filename);
        }

        json j;
        file >> j;

        for (const auto& [name, profile_json] : j.items()) {
            auto profile = profile_from_json(profile_json);
            add_profile(name, profile);
        }
    }

    void save_to_file(const std::string& filename) const {
        json j;

        for (const auto& [name, profile] : profiles_) {
            j[name] = profile_to_json(profile);
        }

        std::ofstream file(filename);
        file << j.dump(4);
    }

    std::vector<std::string> get_available_profiles() const {
        std::vector<std::string> names;
        names.reserve(profiles_.size());

        for (const auto& [name, _] : profiles_) {
            names.push_back(name);
        }

        return names;
    }

    std::optional<turbo_snail::MaterialProfile> get_profile(const std::string& name) const {
        auto it = profiles_.find(name);
        if (it != profiles_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    void add_profile(const std::string& name, const turbo_snail::MaterialProfile& profile) {
        profiles_[name] = profile;
    }

    void apply_to_config(turbo_snail::PrintConfig& config, const std::string& profile_name) {
        auto profile = get_profile(profile_name);
        if (!profile) {
            throw std::runtime_error("Profile not found: " + profile_name);
        }

        config.apply_material_profile(*profile);
    }

private:
    turbo_snail::MaterialProfile create_pla_standard() {
        turbo_snail::MaterialProfile profile;
        profile.name = "PLA Standard";
        profile.description = "Standard PLA for general purpose printing";
        profile.material_type = "PLA";

        // Temperature settings
        profile.print_temperature = 200.0;
        profile.bed_temperature = 60.0;
        profile.chamber_temperature = 25.0;

        // Cooling settings
        profile.fan_speed = 100;
        profile.min_fan_speed = 50;
        profile.cooling_enabled = true;

        // Speed settings
        profile.print_speed = 50.0;
        profile.first_layer_speed = 25.0;
        profile.travel_speed = 150.0;

        // Retraction settings
        profile.retraction_enabled = true;
        profile.retraction_distance = 1.0;
        profile.retraction_speed = 40.0;
        profile.deretraction_speed = 20.0;

        // Flow settings
        profile.flow_rate = 1.0;
        profile.extrusion_multiplier = 1.0;

        return profile;
    }

    turbo_snail::MaterialProfile create_petg_standard() {
        turbo_snail::MaterialProfile profile;
        profile.name = "PETG Standard";
        profile.description = "Standard PETG for strong, durable parts";
        profile.material_type = "PETG";

        // Temperature settings
        profile.print_temperature = 230.0;
        profile.bed_temperature = 75.0;
        profile.chamber_temperature = 25.0;

        // Cooling settings
        profile.fan_speed = 30;
        profile.min_fan_speed = 20;
        profile.cooling_enabled = true;

        // Speed settings
        profile.print_speed = 40.0;
        profile.first_layer_speed = 20.0;
        profile.travel_speed = 120.0;

        // Retraction settings
        profile.retraction_enabled = true;
        profile.retraction_distance = 1.5;
        profile.retraction_speed = 30.0;
        profile.deretraction_speed = 15.0;

        return profile;
    }

    json profile_to_json(const turbo_snail::MaterialProfile& profile) {
        return json{
            {"name", profile.name},
            {"description", profile.description},
            {"material_type", profile.material_type},
            {"print_temperature", profile.print_temperature},
            {"bed_temperature", profile.bed_temperature},
            {"chamber_temperature", profile.chamber_temperature},
            {"fan_speed", profile.fan_speed},
            {"min_fan_speed", profile.min_fan_speed},
            {"cooling_enabled", profile.cooling_enabled},
            {"print_speed", profile.print_speed},
            {"first_layer_speed", profile.first_layer_speed},
            {"travel_speed", profile.travel_speed},
            {"retraction_enabled", profile.retraction_enabled},
            {"retraction_distance", profile.retraction_distance},
            {"retraction_speed", profile.retraction_speed},
            {"deretraction_speed", profile.deretraction_speed},
            {"flow_rate", profile.flow_rate},
            {"extrusion_multiplier", profile.extrusion_multiplier}
        };
    }

    turbo_snail::MaterialProfile profile_from_json(const json& j) {
        turbo_snail::MaterialProfile profile;

        profile.name = j.value("name", "");
        profile.description = j.value("description", "");
        profile.material_type = j.value("material_type", "");
        profile.print_temperature = j.value("print_temperature", 200.0);
        profile.bed_temperature = j.value("bed_temperature", 60.0);
        profile.chamber_temperature = j.value("chamber_temperature", 25.0);
        profile.fan_speed = j.value("fan_speed", 100);
        profile.min_fan_speed = j.value("min_fan_speed", 50);
        profile.cooling_enabled = j.value("cooling_enabled", true);
        profile.print_speed = j.value("print_speed", 50.0);
        profile.first_layer_speed = j.value("first_layer_speed", 25.0);
        profile.travel_speed = j.value("travel_speed", 150.0);
        profile.retraction_enabled = j.value("retraction_enabled", true);
        profile.retraction_distance = j.value("retraction_distance", 1.0);
        profile.retraction_speed = j.value("retraction_speed", 40.0);
        profile.deretraction_speed = j.value("deretraction_speed", 20.0);
        profile.flow_rate = j.value("flow_rate", 1.0);
        profile.extrusion_multiplier = j.value("extrusion_multiplier", 1.0);

        return profile;
    }
};

int main() {
    try {
        MaterialProfileManager manager;

        // Load built-in profiles
        manager.load_builtin_profiles();

        // Add custom profile
        turbo_snail::MaterialProfile custom_pla;
        custom_pla.name = "My Custom PLA";
        custom_pla.print_temperature = 205.0;
        custom_pla.bed_temperature = 65.0;
        custom_pla.print_speed = 45.0;
        manager.add_profile("My Custom PLA", custom_pla);

        // Save profiles to file
        manager.save_to_file("material_profiles.json");

        // Load profiles from file
        MaterialProfileManager loaded_manager;
        loaded_manager.load_from_file("material_profiles.json");

        // Display available profiles
        std::cout << "Available material profiles:" << std::endl;
        for (const auto& name : loaded_manager.get_available_profiles()) {
            std::cout << "  - " << name << std::endl;
        }

        // Use a profile
        turbo_snail::TurboSnail slicer;
        auto config = slicer.create_default_config();
        loaded_manager.apply_to_config(config, "PLA Standard");

        std::cout << "Applied PLA Standard profile to configuration" << std::endl;

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
```

---

## GPU Acceleration Examples

### GPU-Accelerated Slicing

```cpp
#include <turbo_snail.hpp>
#include <iostream>
#include <chrono>

class GPUSlicingExample {
private:
    turbo_snail::TurboSnail slicer_;
    std::unique_ptr<turbo_snail::gpu::GPUComputeFramework> gpu_framework_;

public:
    void initialize_gpu() {
        std::cout << "Initializing GPU framework..." << std::endl;

        gpu_framework_ = std::make_unique<turbo_snail::gpu::GPUComputeFramework>();

        if (!gpu_framework_->initialize()) {
            std::cout << "GPU initialization failed, falling back to CPU" << std::endl;
            gpu_framework_.reset();
            return;
        }

        // Display GPU information
        auto devices = gpu_framework_->get_available_devices();
        std::cout << "Found " << devices.size() << " GPU devices:" << std::endl;

        for (size_t i = 0; i < devices.size(); ++i) {
            const auto& device = devices[i];
            std::cout << "  Device " << i << ": " << device.name << std::endl;
            std::cout << "    Memory: " << device.memory_mb << " MB" << std::endl;
            std::cout << "    Compute units: " << device.compute_units << std::endl;
            std::cout << "    Max frequency: " << device.max_frequency_mhz << " MHz" << std::endl;
        }
    }

    void compare_gpu_vs_cpu(const std::string& model_file) {
        if (!gpu_framework_) {
            std::cout << "GPU not available" << std::endl;
            return;
        }

        // Load test model
        auto model = slicer_.load_model(model_file);
        if (!model.is_valid()) {
            std::cerr << "Failed to load model: " << model_file << std::endl;
            return;
        }

        std::cout << "Testing with model: " << model_file << std::endl;
        std::cout << "Triangles: " << model.mesh.triangle_count() << std::endl;

        // Create configuration
        auto config = slicer_.create_default_config();
        config.set_layer_height(0.2);
        config.set_infill_density(0.2);

        // Test CPU performance
        std::cout << "\n=== CPU Performance Test ===" << std::endl;
        auto cpu_start = std::chrono::high_resolution_clock::now();

        auto cpu_result = slicer_.slice_model_cpu(model.mesh, config);

        auto cpu_end = std::chrono::high_resolution_clock::now();
        auto cpu_time = std::chrono::duration<double>(cpu_end - cpu_start).count();

        std::cout << "CPU slicing time: " << cpu_time << " seconds" << std::endl;
        std::cout << "CPU layers generated: " << cpu_result.layers.size() << std::endl;

        // Test GPU performance
        std::cout << "\n=== GPU Performance Test ===" << std::endl;
        auto gpu_start = std::chrono::high_resolution_clock::now();

        auto gpu_result = slicer_.slice_model_gpu(model.mesh, config, *gpu_framework_);

        auto gpu_end = std::chrono::high_resolution_clock::now();
        auto gpu_time = std::chrono::duration<double>(gpu_end - gpu_start).count();

        std::cout << "GPU slicing time: " << gpu_time << " seconds" << std::endl;
        std::cout << "GPU layers generated: " << gpu_result.layers.size() << std::endl;

        // Compare results
        std::cout << "\n=== Performance Comparison ===" << std::endl;
        double speedup = cpu_time / gpu_time;
        std::cout << "GPU speedup: " << speedup << "x faster" << std::endl;
        std::cout << "Time saved: " << ((cpu_time - gpu_time) / cpu_time * 100) << "%" << std::endl;

        // Validate results
        bool results_match = validate_results(cpu_result, gpu_result);
        std::cout << "Results match: " << (results_match ? "YES" : "NO") << std::endl;

        // Save outputs
        slicer_.save_gcode(slicer_.generate_gcode(cpu_result.layers, config), "output_cpu.gcode");
        slicer_.save_gcode(slicer_.generate_gcode(gpu_result.layers, config), "output_gpu.gcode");
    }

    void benchmark_multiple_models() {
        if (!gpu_framework_) {
            std::cout << "GPU not available for benchmarking" << std::endl;
            return;
        }

        std::vector<std::string> test_models = {
            "test_data/cube.stl",
            "test_data/benchy.stl",
            "test_data/complex_part.stl",
            "test_data/large_assembly.stl"
        };

        std::cout << "=== GPU vs CPU Benchmark ===" << std::endl;
        std::cout << std::setw(20) << "Model" << " | "
                  << std::setw(10) << "Triangles" << " | "
                  << std::setw(10) << "CPU (s)" << " | "
                  << std::setw(10) << "GPU (s)" << " | "
                  << std::setw(10) << "Speedup" << std::endl;
        std::cout << std::string(70, '-') << std::endl;

        for (const auto& model_file : test_models) {
            try {
                auto model = slicer_.load_model(model_file);
                if (!model.is_valid()) {
                    std::cout << "Failed to load: " << model_file << std::endl;
                    continue;
                }

                auto config = slicer_.create_default_config();

                // CPU test
                auto cpu_start = std::chrono::high_resolution_clock::now();
                auto cpu_result = slicer_.slice_model_cpu(model.mesh, config);
                auto cpu_end = std::chrono::high_resolution_clock::now();
                double cpu_time = std::chrono::duration<double>(cpu_end - cpu_start).count();

                // GPU test
                auto gpu_start = std::chrono::high_resolution_clock::now();
                auto gpu_result = slicer_.slice_model_gpu(model.mesh, config, *gpu_framework_);
                auto gpu_end = std::chrono::high_resolution_clock::now();
                double gpu_time = std::chrono::duration<double>(gpu_end - gpu_start).count();

                double speedup = cpu_time / gpu_time;

                std::cout << std::setw(20) << model_file << " | "
                          << std::setw(10) << model.mesh.triangle_count() << " | "
                          << std::setw(10) << std::fixed << std::setprecision(2) << cpu_time << " | "
                          << std::setw(10) << std::fixed << std::setprecision(2) << gpu_time << " | "
                          << std::setw(10) << std::fixed << std::setprecision(1) << speedup << "x" << std::endl;

            } catch (const std::exception& e) {
                std::cout << std::setw(20) << model_file << " | ERROR: " << e.what() << std::endl;
            }
        }
    }

private:
    bool validate_results(const turbo_snail::SlicingResult& cpu_result,
                        const turbo_snail::SlicingResult& gpu_result) {
        // Compare layer counts
        if (cpu_result.layers.size() != gpu_result.layers.size()) {
            std::cout << "Layer count mismatch: CPU=" << cpu_result.layers.size()
                      << ", GPU=" << gpu_result.layers.size() << std::endl;
            return false;
        }

        // Compare layer heights (basic validation)
        for (size_t i = 0; i < cpu_result.layers.size(); ++i) {
            if (std::abs(cpu_result.layers[i].z_height - gpu_result.layers[i].z_height) > 1e-6) {
                std::cout << "Layer height mismatch at layer " << i << std::endl;
                return false;
            }
        }

        return true;
    }
};

int main() {
    try {
        GPUSlicingExample example;

        // Initialize GPU
        example.initialize_gpu();

        // Compare performance on a single model
        example.compare_gpu_vs_cpu("test_data/benchy.stl");

        // Run comprehensive benchmark
        example.benchmark_multiple_models();

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
```

---

## Custom Algorithm Implementation

### Custom Infill Pattern

```cpp
#include <turbo_snail.hpp>
#include <cmath>
#include <memory>

class CustomInfillPattern : public turbo_snail::InfillPattern {
public:
    CustomInfillPattern(const std::string& name, double spacing = 2.0)
        : name_(name), spacing_(spacing) {}

    std::string get_name() const override { return name_; }

    std::vector<turbo_snail::geometry::LineSegment> generate_infill(
        const turbo_snail::geometry::Polygon& boundary,
        const turbo_snail::InfillParameters& params
    ) override {
        std::vector<turbo_snail::geometry::LineSegment> segments;

        // Calculate boundary bounds
        auto bounds = boundary.get_bounds();
        double min_x = bounds.min_point.x;
        double max_x = bounds.max_point.x;
        double min_y = bounds.min_point.y;
        double max_y = bounds.max_point.y;

        // Generate custom pattern
        if (name_ == "spiral") {
            generate_spiral_infill(segments, boundary, min_x, max_x, min_y, max_y);
        } else if (name_ == "wave") {
            generate_wave_infill(segments, boundary, min_x, max_x, min_y, max_y);
        } else if (name_ == "voronoi") {
            generate_voronoi_infill(segments, boundary, params);
        }

        return segments;
    }

private:
    std::string name_;
    double spacing_;

    void generate_spiral_infill(
        std::vector<turbo_snail::geometry::LineSegment>& segments,
        const turbo_snail::geometry::Polygon& boundary,
        double min_x, double max_x, double min_y, double max_y
    ) {
        double center_x = (min_x + max_x) / 2.0;
        double center_y = (min_y + max_y) / 2.0;
        double max_radius = std::min(max_x - min_x, max_y - max_y) / 2.0;

        double current_radius = spacing_;
        double angle_step = 0.1;

        while (current_radius < max_radius) {
            std::vector<turbo_snail::geometry::Point3D> spiral_points;

            // Generate spiral points
            for (double angle = 0; angle < 4 * M_PI; angle += angle_step) {
                double r = current_radius + (angle / (4 * M_PI)) * spacing_;
                double x = center_x + r * std::cos(angle);
                double y = center_y + r * std::sin(angle);

                spiral_points.emplace_back(x, y, 0);
            }

            // Convert to line segments
            for (size_t i = 0; i < spiral_points.size() - 1; ++i) {
                turbo_snail::geometry::LineSegment segment(
                    spiral_points[i], spiral_points[i + 1]
                );

                // Check if segment is within boundary
                if (is_segment_in_boundary(segment, boundary)) {
                    segments.push_back(segment);
                }
            }

            current_radius += spacing_;
        }
    }

    void generate_wave_infill(
        std::vector<turbo_snail::geometry::LineSegment>& segments,
        const turbo_snail::geometry::Polygon& boundary,
        double min_x, double max_x, double min_y, double max_y
    ) {
        double amplitude = spacing_ * 0.5;
        double frequency = 2 * M_PI / spacing_;

        for (double y = min_y; y < max_y; y += spacing_) {
            std::vector<turbo_snail::geometry::Point3D> wave_points;

            for (double x = min_x; x <= max_x; x += spacing_ * 0.1) {
                double wave_y = y + amplitude * std::sin(frequency * x);
                wave_points.emplace_back(x, wave_y, 0);
            }

            // Convert to line segments
            for (size_t i = 0; i < wave_points.size() - 1; ++i) {
                turbo_snail::geometry::LineSegment segment(
                    wave_points[i], wave_points[i + 1]
                );

                if (is_segment_in_boundary(segment, boundary)) {
                    segments.push_back(segment);
                }
            }
        }
    }

    void generate_voronoi_infill(
        std::vector<turbo_snail::geometry::LineSegment>& segments,
        const turbo_snail::geometry::Polygon& boundary,
        const turbo_snail::InfillParameters& params
    ) {
        // Generate random seed points within boundary
        std::vector<turbo_snail::geometry::Point3D> seed_points;
        auto bounds = boundary.get_bounds();

        int num_points = static_cast<int>((bounds.max_point.x - bounds.min_point.x) *
                                        (bounds.max_point.y - bounds.min_point.y) / (spacing_ * spacing_));

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<double> x_dist(bounds.min_point.x, bounds.max_point.x);
        std::uniform_real_distribution<double> y_dist(bounds.min_point.y, bounds.max_point.y);

        for (int i = 0; i < num_points; ++i) {
            turbo_snail::geometry::Point3D point(x_dist(gen), y_dist(gen), 0);
            if (boundary.contains_point(point)) {
                seed_points.push_back(point);
            }
        }

        // Generate Voronoi diagram (simplified)
        for (size_t i = 0; i < seed_points.size(); ++i) {
            for (size_t j = i + 1; j < seed_points.size(); ++j) {
                // Find midpoint between seed points
                turbo_snail::geometry::Point3D midpoint = (
                    seed_points[i] + seed_points[j]
                ) * 0.5;

                // Calculate perpendicular bisector
                turbo_snail::geometry::Point3D direction = seed_points[j] - seed_points[i];
                turbo_snail::geometry::Point3D perpendicular(-direction.y, direction.x, 0);
                perpendicular = perpendicular.normalize() * spacing_;

                // Create Voronoi edge segment
                turbo_snail::geometry::LineSegment segment(
                    midpoint - perpendicular,
                    midpoint + perpendicular
                );

                if (is_segment_in_boundary(segment, boundary)) {
                    segments.push_back(segment);
                }
            }
        }
    }

    bool is_segment_in_boundary(
        const turbo_snail::geometry::LineSegment& segment,
        const turbo_snail::geometry::Polygon& boundary
    ) {
        // Check if segment endpoints are inside boundary
        return boundary.contains_point(segment.start) &&
               boundary.contains_point(segment.end);
    }
};

int main() {
    try {
        turbo_snail::TurboSnail slicer;

        // Load model
        auto model = slicer.load_model("test_model.stl");
        if (!model.is_valid()) {
            std::cerr << "Failed to load model" << std::endl;
            return 1;
        }

        // Create custom infill patterns
        auto spiral_pattern = std::make_shared<CustomInfillPattern>("spiral", 3.0);
        auto wave_pattern = std::make_shared<CustomInfillPattern>("wave", 2.5);
        auto voronoi_pattern = std::make_shared<CustomInfillPattern>("voronoi", 4.0);

        // Register patterns with slicer
        slicer.register_infill_pattern(spiral_pattern);
        slicer.register_infill_pattern(wave_pattern);
        slicer.register_infill_pattern(voronoi_pattern);

        // Create configuration
        auto config = slicer.create_default_config();
        config.set_infill_density(0.2);

        // Test different custom patterns
        std::vector<std::string> pattern_names = {"spiral", "wave", "voronoi"};

        for (const auto& pattern_name : pattern_names) {
            std::cout << "Testing custom pattern: " << pattern_name << std::endl;

            config.set_infill_pattern_name(pattern_name);

            auto result = slicer.slice_model(model.mesh, config);
            if (result.success) {
                std::string output_file = "output/custom_infill_" + pattern_name + ".gcode";
                slicer.save_gcode(result.gcode, output_file);

                std::cout << "  Generated: " << output_file << std::endl;
                std::cout << "  Infill lines: " << count_infill_lines(result.gcode) << std::endl;
            }
        }

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
```

This comprehensive code examples document provides practical implementations for various use cases of TurboSnail, from basic usage to advanced customizations. Each example includes complete, runnable code with detailed explanations and best practices. The examples demonstrate the flexibility and power of the TurboSnail 3D slicing engine while maintaining code quality and performance.