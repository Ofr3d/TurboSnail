/**
 * @file gpu_tests.cpp
 * @brief Implementation of GPU acceleration system tests
 */

#include "testing_framework.hpp"
#include "../gpu/gpu_acceleration.hpp"
#include <iostream>
#include <random>
#include <chrono>

namespace turbo_snail {
namespace testing {

// GPU Tests Implementation
TestExecutionResult GPUTests::test_gpu_initialization() {
    TestExecutionResult result;

    try {
        gpu::GPUAccelerationManager gpu_manager;

        auto start_time = std::chrono::steady_clock::now();
        bool initialized = gpu_manager.initialize();
        auto end_time = std::chrono::steady_clock::now();

        if (initialized) {
            result.result = TestResult::PASSED;
            result.message = "GPU system initialized successfully";

            // Validate GPU capabilities
            auto capabilities = gpu_manager.get_gpu_capabilities();
            if (capabilities.compute_units > 0 && capabilities.memory_size_mb > 0) {
                result.message += " - Compute units: " + std::to_string(capabilities.compute_units) +
                                ", Memory: " + std::to_string(capabilities.memory_size_mb) + "MB";
            } else {
                result.result = TestResult::FAILED;
                result.message = "GPU initialization succeeded but capabilities are invalid";
            }
        } else {
            result.result = TestResult::FAILED;
            result.message = "GPU system failed to initialize";
            result.errors.push_back("GPU initialization returned false");
        }

        gpu_manager.shutdown();

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during GPU initialization: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult GPUTests::test_buffer_management() {
    TestExecutionResult result;

    try {
        gpu::GPUAccelerationManager gpu_manager;
        if (!gpu_manager.initialize()) {
            result.result = TestResult::FAILED;
            result.message = "Failed to initialize GPU for buffer management test";
            return result;
        }

        // Test buffer creation
        const size_t buffer_size = 1024 * 1024; // 1MB
        auto buffer_id = gpu_manager.create_buffer(buffer_size);

        if (buffer_id == gpu::GPUAccelerationManager::INVALID_BUFFER_ID) {
            result.result = TestResult::FAILED;
            result.message = "Failed to create GPU buffer";
            result.errors.push_back("Buffer creation returned invalid ID");
            return result;
        }

        // Test buffer upload
        std::vector<float> test_data(buffer_size / sizeof(float));
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<float> dis(0.0f, 1.0f);

        for (auto& value : test_data) {
            value = dis(gen);
        }

        bool upload_success = gpu_manager.upload_buffer(buffer_id, test_data.data(), buffer_size);
        if (!upload_success) {
            result.result = TestResult::FAILED;
            result.message = "Failed to upload data to GPU buffer";
            result.errors.push_back("Buffer upload operation failed");
            return result;
        }

        // Test buffer download
        std::vector<float> downloaded_data(test_data.size());
        bool download_success = gpu_manager.download_buffer(buffer_id, downloaded_data.data(), buffer_size);

        if (!download_success) {
            result.result = TestResult::FAILED;
            result.message = "Failed to download data from GPU buffer";
            result.errors.push_back("Buffer download operation failed");
            return result;
        }

        // Validate data integrity
        bool data_integrity_valid = true;
        for (size_t i = 0; i < test_data.size(); ++i) {
            if (std::abs(test_data[i] - downloaded_data[i]) > 1e-6f) {
                data_integrity_valid = false;
                break;
            }
        }

        if (!data_integrity_valid) {
            result.result = TestResult::FAILED;
            result.message = "Data integrity check failed after GPU buffer operations";
            result.errors.push_back("Downloaded data doesn't match uploaded data");
            return result;
        }

        // Test buffer destruction
        bool destroy_success = gpu_manager.destroy_buffer(buffer_id);
        if (!destroy_success) {
            result.result = TestResult::FAILED;
            result.message = "Failed to destroy GPU buffer";
            result.errors.push_back("Buffer destruction failed");
            return result;
        }

        result.result = TestResult::PASSED;
        result.message = "GPU buffer management test completed successfully";

        gpu_manager.shutdown();

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during GPU buffer management test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult GPUTests::test_compute_operations() {
    TestExecutionResult result;

    try {
        gpu::GPUAccelerationManager gpu_manager;
        if (!gpu_manager.initialize()) {
            result.result = TestResult::FAILED;
            result.message = "Failed to initialize GPU for compute operations test";
            return result;
        }

        // Test simple compute operation (vector addition)
        const size_t vector_size = 1024;
        std::vector<float> vector_a(vector_size);
        std::vector<float> vector_b(vector_size);
        std::vector<float> vector_c(vector_size);

        // Initialize test data
        for (size_t i = 0; i < vector_size; ++i) {
            vector_a[i] = static_cast<float>(i);
            vector_b[i] = static_cast<float>(i * 2);
        }

        // Create GPU buffers
        auto buffer_a = gpu_manager.create_buffer(vector_size * sizeof(float));
        auto buffer_b = gpu_manager.create_buffer(vector_size * sizeof(float));
        auto buffer_c = gpu_manager.create_buffer(vector_size * sizeof(float));

        if (buffer_a == gpu::GPUAccelerationManager::INVALID_BUFFER_ID ||
            buffer_b == gpu::GPUAccelerationManager::INVALID_BUFFER_ID ||
            buffer_c == gpu::GPUAccelerationManager::INVALID_BUFFER_ID) {
            result.result = TestResult::FAILED;
            result.message = "Failed to create GPU buffers for compute test";
            result.errors.push_back("Buffer creation failed");
            return result;
        }

        // Upload data to GPU
        if (!gpu_manager.upload_buffer(buffer_a, vector_a.data(), vector_size * sizeof(float)) ||
            !gpu_manager.upload_buffer(buffer_b, vector_b.data(), vector_size * sizeof(float))) {
            result.result = TestResult::FAILED;
            result.message = "Failed to upload data to GPU for compute test";
            result.errors.push_back("Buffer upload failed");
            return result;
        }

        // Execute compute operation (simplified - would need actual compute shader)
        bool compute_success = gpu_manager.execute_compute_operation(buffer_a, buffer_b, buffer_c, vector_size);

        if (!compute_success) {
            result.result = TestResult::FAILED;
            result.message = "GPU compute operation failed";
            result.errors.push_back("Compute operation returned false");
            return result;
        }

        // Download results
        if (!gpu_manager.download_buffer(buffer_c, vector_c.data(), vector_size * sizeof(float))) {
            result.result = TestResult::FAILED;
            result.message = "Failed to download compute results from GPU";
            result.errors.push_back("Buffer download failed");
            return result;
        }

        // Validate results (vector addition: c = a + b)
        bool results_valid = true;
        for (size_t i = 0; i < vector_size; ++i) {
            float expected = vector_a[i] + vector_b[i];
            if (std::abs(vector_c[i] - expected) > 1e-6f) {
                results_valid = false;
                result.errors.push_back("Invalid result at index " + std::to_string(i) +
                                      ": expected " + std::to_string(expected) +
                                      ", got " + std::to_string(vector_c[i]));
                break;
            }
        }

        if (!results_valid) {
            result.result = TestResult::FAILED;
            result.message = "GPU compute operation results validation failed";
            return result;
        }

        // Cleanup
        gpu_manager.destroy_buffer(buffer_a);
        gpu_manager.destroy_buffer(buffer_b);
        gpu_manager.destroy_buffer(buffer_c);

        result.result = TestResult::PASSED;
        result.message = "GPU compute operations test completed successfully";

        gpu_manager.shutdown();

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during GPU compute operations test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult GPUTests::test_memory_transfer() {
    TestExecutionResult result;

    try {
        gpu::GPUAccelerationManager gpu_manager;
        if (!gpu_manager.initialize()) {
            result.result = TestResult::FAILED;
            result.message = "Failed to initialize GPU for memory transfer test";
            return result;
        }

        // Test various buffer sizes
        std::vector<size_t> test_sizes = {1024, 1024*1024, 10*1024*1024}; // 1KB, 1MB, 10MB

        for (size_t test_size : test_sizes) {
            std::vector<float> test_data(test_size / sizeof(float));

            // Fill test data
            for (size_t i = 0; i < test_data.size(); ++i) {
                test_data[i] = static_cast<float>(i);
            }

            // Create buffer
            auto buffer_id = gpu_manager.create_buffer(test_size);
            if (buffer_id == gpu::GPUAccelerationManager::INVALID_BUFFER_ID) {
                result.result = TestResult::FAILED;
                result.message = "Failed to create buffer of size " + std::to_string(test_size);
                result.errors.push_back("Buffer creation failed for size: " + std::to_string(test_size));
                return result;
            }

            // Test upload
            auto upload_start = std::chrono::high_resolution_clock::now();
            bool upload_success = gpu_manager.upload_buffer(buffer_id, test_data.data(), test_size);
            auto upload_end = std::chrono::high_resolution_clock::now();

            if (!upload_success) {
                result.result = TestResult::FAILED;
                result.message = "Failed to upload buffer of size " + std::to_string(test_size);
                result.errors.push_back("Buffer upload failed for size: " + std::to_string(test_size));
                return result;
            }

            // Test download
            std::vector<float> downloaded_data(test_data.size());
            auto download_start = std::chrono::high_resolution_clock::now();
            bool download_success = gpu_manager.download_buffer(buffer_id, downloaded_data.data(), test_size);
            auto download_end = std::chrono::high_resolution_clock::now();

            if (!download_success) {
                result.result = TestResult::FAILED;
                result.message = "Failed to download buffer of size " + std::to_string(test_size);
                result.errors.push_back("Buffer download failed for size: " + std::to_string(test_size));
                return result;
            }

            // Validate data
            bool data_valid = true;
            for (size_t i = 0; i < test_data.size(); ++i) {
                if (std::abs(test_data[i] - downloaded_data[i]) > 1e-6f) {
                    data_valid = false;
                    break;
                }
            }

            if (!data_valid) {
                result.result = TestResult::FAILED;
                result.message = "Data validation failed for buffer size " + std::to_string(test_size);
                result.errors.push_back("Data integrity check failed for size: " + std::to_string(test_size));
                return result;
            }

            // Calculate transfer rates
            auto upload_time = std::chrono::duration_cast<std::chrono::microseconds>(upload_end - upload_start);
            auto download_time = std::chrono::duration_cast<std::chrono::microseconds>(download_end - download_start);

            double upload_rate = (test_size / 1024.0 / 1024.0) / (upload_time.count() / 1000000.0); // MB/s
            double download_rate = (test_size / 1024.0 / 1024.0) / (download_time.count() / 1000000.0); // MB/s

            result.message += " Size: " + std::to_string(test_size) + "B, Upload: " +
                             std::to_string(upload_rate).substr(0, 5) + "MB/s, Download: " +
                             std::to_string(download_rate).substr(0, 5) + "MB/s";

            // Cleanup
            gpu_manager.destroy_buffer(buffer_id);
        }

        result.result = TestResult::PASSED;
        result.message = "GPU memory transfer test completed successfully" + result.message;

        gpu_manager.shutdown();

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during GPU memory transfer test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult GPUTests::test_shader_compilation() {
    TestExecutionResult result;

    try {
        gpu::GPUAccelerationManager gpu_manager;
        if (!gpu_manager.initialize()) {
            result.result = TestResult::FAILED;
            result.message = "Failed to initialize GPU for shader compilation test";
            return result;
        }

        // Simple compute shader for testing
        const char* compute_shader_source = R"(
            __kernel void vector_add(__global const float* a,
                                    __global const float* b,
                                    __global float* c,
                                    int n) {
                int i = get_global_id(0);
                if (i < n) {
                    c[i] = a[i] + b[i];
                }
            }
        )";

        // Test shader compilation
        auto shader_id = gpu_manager.create_compute_shader(compute_shader_source);

        if (shader_id == gpu::GPUAccelerationManager::INVALID_SHADER_ID) {
            result.result = TestResult::FAILED;
            result.message = "Failed to compile compute shader";
            result.errors.push_back("Shader compilation returned invalid ID");
            return result;
        }

        // Test shader validation
        bool shader_valid = gpu_manager.validate_shader(shader_id);
        if (!shader_valid) {
            result.result = TestResult::FAILED;
            result.message = "Compiled shader is not valid";
            result.errors.push_back("Shader validation failed");
            return result;
        }

        // Test shader execution with small dataset
        const size_t test_size = 256;
        std::vector<float> test_a(test_size, 1.0f);
        std::vector<float> test_b(test_size, 2.0f);
        std::vector<float> test_c(test_size, 0.0f);

        // Create buffers
        auto buffer_a = gpu_manager.create_buffer(test_size * sizeof(float));
        auto buffer_b = gpu_manager.create_buffer(test_size * sizeof(float));
        auto buffer_c = gpu_manager.create_buffer(test_size * sizeof(float));

        if (buffer_a == gpu::GPUAccelerationManager::INVALID_BUFFER_ID ||
            buffer_b == gpu::GPUAccelerationManager::INVALID_BUFFER_ID ||
            buffer_c == gpu::GPUAccelerationManager::INVALID_BUFFER_ID) {
            result.result = TestResult::FAILED;
            result.message = "Failed to create buffers for shader test";
            result.errors.push_back("Buffer creation failed");
            return result;
        }

        // Upload data
        if (!gpu_manager.upload_buffer(buffer_a, test_a.data(), test_size * sizeof(float)) ||
            !gpu_manager.upload_buffer(buffer_b, test_b.data(), test_size * sizeof(float))) {
            result.result = TestResult::FAILED;
            result.message = "Failed to upload data for shader test";
            result.errors.push_back("Buffer upload failed");
            return result;
        }

        // Execute shader
        bool shader_exec_success = gpu_manager.execute_shader(shader_id, buffer_a, buffer_b, buffer_c, test_size);

        if (!shader_exec_success) {
            result.result = TestResult::FAILED;
            result.message = "Failed to execute compute shader";
            result.errors.push_back("Shader execution failed");
            return result;
        }

        // Download and validate results
        if (!gpu_manager.download_buffer(buffer_c, test_c.data(), test_size * sizeof(float))) {
            result.result = TestResult::FAILED;
            result.message = "Failed to download shader results";
            result.errors.push_back("Buffer download failed");
            return result;
        }

        // Validate shader results
        for (size_t i = 0; i < test_size; ++i) {
            if (std::abs(test_c[i] - 3.0f) > 1e-6f) {
                result.result = TestResult::FAILED;
                result.message = "Shader computation results invalid";
                result.errors.push_back("Expected 3.0, got " + std::to_string(test_c[i]) + " at index " + std::to_string(i));
                return result;
            }
        }

        // Cleanup
        gpu_manager.destroy_shader(shader_id);
        gpu_manager.destroy_buffer(buffer_a);
        gpu_manager.destroy_buffer(buffer_b);
        gpu_manager.destroy_buffer(buffer_c);

        result.result = TestResult::PASSED;
        result.message = "GPU shader compilation test completed successfully";

        gpu_manager.shutdown();

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during GPU shader compilation test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult GPUTests::test_gpu_fallback() {
    TestExecutionResult result;

    try {
        // Test fallback behavior when GPU is not available
        // This test simulates GPU failure scenarios

        gpu::GPUAccelerationManager gpu_manager;

        // Test initialization with force CPU fallback
        gpu_manager.set_force_cpu_fallback(true);
        bool initialized = gpu_manager.initialize();

        if (!initialized) {
            result.result = TestResult::FAILED;
            result.message = "CPU fallback initialization failed";
            result.errors.push_back("Even CPU fallback should work");
            return result;
        }

        // Test that CPU fallback reports correct capabilities
        auto capabilities = gpu_manager.get_gpu_capabilities();
        if (capabilities.compute_units == 0) {
            result.result = TestResult::FAILED;
            result.message = "CPU fallback should report compute capabilities";
            result.errors.push_back("Fallback should simulate compute capabilities");
            return result;
        }

        // Test buffer operations in fallback mode
        const size_t test_size = 1024;
        std::vector<float> test_data(test_size, 1.0f);

        auto buffer_id = gpu_manager.create_buffer(test_size * sizeof(float));
        if (buffer_id == gpu::GPUAccelerationManager::INVALID_BUFFER_ID) {
            result.result = TestResult::FAILED;
            result.message = "CPU fallback buffer creation failed";
            result.errors.push_back("Fallback should support buffer creation");
            return result;
        }

        bool upload_success = gpu_manager.upload_buffer(buffer_id, test_data.data(), test_size * sizeof(float));
        if (!upload_success) {
            result.result = TestResult::FAILED;
            result.message = "CPU fallback buffer upload failed";
            result.errors.push_back("Fallback should support buffer upload");
            return result;
        }

        std::vector<float> downloaded_data(test_size);
        bool download_success = gpu_manager.download_buffer(buffer_id, downloaded_data.data(), test_size * sizeof(float));

        if (!download_success) {
            result.result = TestResult::FAILED;
            result.message = "CPU fallback buffer download failed";
            result.errors.push_back("Fallback should support buffer download");
            return result;
        }

        // Validate fallback operations preserve data
        bool data_valid = true;
        for (size_t i = 0; i < test_data.size(); ++i) {
            if (std::abs(test_data[i] - downloaded_data[i]) > 1e-6f) {
                data_valid = false;
                break;
            }
        }

        if (!data_valid) {
            result.result = TestResult::FAILED;
            result.message = "CPU fallback data integrity failed";
            result.errors.push_back("Fallback should preserve data integrity");
            return result;
        }

        gpu_manager.destroy_buffer(buffer_id);
        gpu_manager.shutdown();

        result.result = TestResult::PASSED;
        result.message = "GPU fallback test completed successfully";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during GPU fallback test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

} // namespace testing
} // namespace turbo_snail