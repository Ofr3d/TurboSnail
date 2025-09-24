/**
 * @file comprehensive_memory_leak_detection.cpp
 * @brief Comprehensive memory leak detection and validation system
 */

#include <gtest/gtest.h>
#include <memory>
#include <chrono>
#include <thread>
#include <fstream>
#include <iomanip>
#include <map>
#include <atomic>

#include "../../engine/slice_engine.hpp"
#include "../../input/multi_format_loader.hpp"
#include "../../output/gcode_generator.hpp"
#include "../../utils/memory_leak_detector.hpp"
#include "../../utils/memory_pool.hpp"

using namespace turbo_snail;

namespace {
    class ComprehensiveMemoryLeakDetection : public ::testing::Test {
    protected:
        void SetUp() override {
            // Initialize memory monitoring
            initial_memory_ = get_current_memory_usage();
            memory_detector_ = std::make_unique<MemoryLeakDetector>();
            memory_pool_ = std::make_unique<MemoryPool>(1024 * 1024); // 1MB pool

            // Enable detailed memory tracking
            memory_detector_->enable_tracking();
            memory_detector_->set_stack_trace_depth(10);

            // Initialize test components
            engine_ = std::make_unique<SliceEngine>();
            loader_ = std::make_unique<MultiFormatLoader>();
            generator_ = std::make_unique<GCodeGenerator>();

            // Setup test scenarios
            setup_test_scenarios();
        }

        void TearDown() override {
            // Final memory check
            final_memory_ = get_current_memory_usage();
            total_memory_increase_ = final_memory_ - initial_memory_;

            // Generate memory report
            generate_memory_report();

            // Cleanup
            memory_detector_->disable_tracking();
            memory_detector_.reset();
            memory_pool_.reset();
            engine_.reset();
            loader_.reset();
            generator_.reset();
        }

        void setup_test_scenarios() {
            scenarios_ = {
                {"Basic Cube Slicing", "Small mesh with simple geometry", 12, 8},
                {"Complex Geometry", "Complex organic shape", 5000, 10000},
                {"Large Model", "High polygon count model", 50000, 100000},
                {"Multiple Iterations", "Repeated operations on same mesh", 1000, 2000},
                {"Mixed Operations", "Loading + Slicing + G-code generation", 2500, 5000},
                {"Stress Test", "Very large model stress test", 200000, 400000}
            };
        }

        std::shared_ptr<Mesh> create_test_mesh(int vertex_count, int face_count) {
            auto mesh = std::make_shared<Mesh>();

            // Generate vertices with predictable patterns for memory analysis
            std::srand(42); // Fixed seed for reproducible memory usage
            for (int i = 0; i < vertex_count; ++i) {
                double x = (i % 100) * 1.0;
                double y = ((i / 100) % 100) * 1.0;
                double z = (i / 10000) * 1.0;

                mesh->add_vertex(Vertex(x, y, z));
            }

            // Generate faces
            for (int i = 0; i < face_count && i < vertex_count - 2; ++i) {
                mesh->add_face(Face(i % vertex_count, (i + 1) % vertex_count, (i + 2) % vertex_count));
            }

            mesh->calculate_normals();
            return mesh;
        }

        // Memory tracking helpers
        size_t get_current_memory_usage() {
            PROCESS_MEMORY_COUNTERS pmc;
            if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
                return pmc.WorkingSetSize;
            }
            return 0;
        }

        size_t get_heap_memory_usage() {
            // Get heap memory usage through memory detector
            if (memory_detector_) {
                return memory_detector_->get_tracked_memory_usage();
            }
            return 0;
        }

        void log_memory_snapshot(const std::string& label) {
            size_t current = get_current_memory_usage();
            size_t heap = get_heap_memory_usage();

            std::cout << std::left << std::setw(30) << label
                      << "Total: " << std::setw(10) << current / (1024 * 1024) << "MB"
                      << "Heap: " << std::setw(10) << heap / (1024) << "KB"
                      << "Leaks: " << std::setw(10) << memory_detector_->get_leak_count() << "\n";
        }

        void generate_memory_report() {
            std::ofstream report("memory_leak_report.md");
            if (!report.is_open()) {
                return;
            }

            report << "# TurboSnail Memory Leak Detection Report\n\n";
            report << "Generated: " << std::chrono::system_clock::now().time_since_epoch().count() << "\n\n";

            report << "## Memory Usage Summary\n\n";
            report << "- Initial Memory: " << initial_memory_ / (1024 * 1024) << " MB\n";
            report << "- Final Memory: " << final_memory_ / (1024 * 1024) << " MB\n";
            report << "- Total Increase: " << total_memory_increase_ / (1024 * 1024) << " MB\n";
            report << "- Detected Leaks: " << memory_detector_->get_leak_count() << "\n";
            report << "- Tracked Allocations: " << memory_detector_->get_allocation_count() << "\n";
            report << "- Tracked Deallocations: " << memory_detector_->get_deallocation_count() << "\n\n";

            if (memory_detector_->get_leak_count() > 0) {
                report << "## Memory Leak Details\n\n";
                auto leaks = memory_detector_->get_leak_details();
                for (const auto& leak : leaks) {
                    report << "### Leak #" << leak.id << "\n";
                    report << "- **Size**: " << leak.size << " bytes\n";
                    report << "- **Type**: " << leak.type << "\n";
                    report << "- **Allocation Count**: " << leak.allocation_count << "\n";
                    report << "- **Total Loss**: " << leak.total_loss << " bytes\n";
                    report << "- **Call Stack**: `" << leak.call_stack << "`\n\n";
                }
            }

            report << "## Recommendations\n\n";
            if (total_memory_increase_ > 10 * 1024 * 1024) {
                report << "- **High Memory Growth**: Total memory increase of " << total_memory_increase_ / (1024 * 1024) << " MB detected. Investigate potential memory leaks.\n";
            }
            if (memory_detector_->get_leak_count() > 0) {
                report << "- **Memory Leaks Detected**: " << memory_detector_->get_leak_count() << " memory leaks found. Review leak details above.\n";
            }
            if (memory_detector_->get_allocation_count() - memory_detector_->get_deallocation_count() > 100) {
                report << "- **Allocation Imbalance**: More allocations than deallocations detected. Check for proper cleanup.\n";
            }

            report << "\n---\n*Report generated by TurboSnail Comprehensive Memory Leak Detection*\n";
            report.close();
        }

        // Test scenario data structure
        struct TestScenario {
            std::string name;
            std::string description;
            int vertex_count;
            int face_count;
        };

        size_t initial_memory_;
        size_t final_memory_;
        size_t total_memory_increase_;

        std::unique_ptr<MemoryLeakDetector> memory_detector_;
        std::unique_ptr<MemoryPool> memory_pool_;
        std::unique_ptr<SliceEngine> engine_;
        std::unique_ptr<MultiFormatLoader> loader_;
        std::unique_ptr<GCodeGenerator> generator_;

        std::vector<TestScenario> scenarios_;
    };

    // Basic memory leak detection test
    TEST_F(ComprehensiveMemoryLeakDetection, BasicMemoryLeakDetection) {
        std::cout << "\n=== BASIC MEMORY LEAK DETECTION ===\n";
        log_memory_snapshot("Initial State");

        const int iterations = 100;
        size_t initial_tracked = memory_detector_->get_tracked_memory_usage();

        for (int i = 0; i < iterations; ++i) {
            // Create and destroy mesh
            auto mesh = create_test_mesh(1000, 2000);
            ASSERT_NE(mesh, nullptr);

            // Slice mesh
            SliceConfig config;
            config.layer_height = 0.2;
            auto slice_result = engine_->slice_mesh(mesh, config);

            // Generate G-code
            std::string gcode = generator_->generate_gcode(mesh, config);

            // Objects should be automatically cleaned up when they go out of scope
        }

        log_memory_snapshot("After " + std::to_string(iterations) + " iterations");
        size_t final_tracked = memory_detector_->get_tracked_memory_usage();

        std::cout << "Tracked memory change: " << (final_tracked - initial_tracked) / 1024 << " KB\n";
        std::cout << "Detected leaks: " << memory_detector_->get_leak_count() << "\n";

        // Assertions for memory leak detection
        EXPECT_LT(final_tracked - initial_tracked, 1024 * 1024); // Less than 1MB tracked memory increase
        EXPECT_EQ(memory_detector_->get_leak_count(), 0); // No memory leaks should be detected
    }

    // Mesh processing memory leak test
    TEST_F(ComprehensiveMemoryLeakDetection, MeshProcessingMemoryLeak) {
        std::cout << "\n=== MESH PROCESSING MEMORY LEAK TEST ===\n";
        log_memory_snapshot("Initial State");

        memory_detector_->start_leak_detection();

        for (const auto& scenario : scenarios_) {
            std::cout << "Testing: " << scenario.name << "\n";

            auto mesh = create_test_mesh(scenario.vertex_count, scenario.face_count);
            ASSERT_NE(mesh, nullptr);

            // Perform various mesh operations
            mesh->calculate_normals();
            mesh->calculate_bounding_box();
            mesh->calculate_volume();
            mesh->validate_mesh();

            // Force mesh processing that might allocate memory
            auto optimized_mesh = mesh->optimize_mesh();
            auto repaired_mesh = mesh->repair_mesh();

            log_memory_snapshot("After " + scenario.name);
        }

        memory_detector_->stop_leak_detection();
        auto leaks = memory_detector_->get_leak_details();

        std::cout << "Mesh processing leaks detected: " << leaks.size() << "\n";

        // Log any leaks found
        for (const auto& leak : leaks) {
            std::cout << "  Leak: " << leak.size << " bytes, Type: " << leak.type << "\n";
        }

        EXPECT_LE(leaks.size(), 5); // Allow for minimal leaks in complex operations
    }

    // Slicing engine memory leak test
    TEST_F(ComprehensiveMemoryLeakDetection, SlicingEngineMemoryLeak) {
        std::cout << "\n=== SLICING ENGINE MEMORY LEAK TEST ===\n";
        log_memory_snapshot("Initial State");

        memory_detector_->start_leak_detection();

        for (const auto& scenario : scenarios_) {
            if (scenario.name.find("Stress") != std::string::npos) continue; // Skip stress test for this test

            std::cout << "Testing: " << scenario.name << "\n";

            auto mesh = create_test_mesh(scenario.vertex_count, scenario.face_count);
            ASSERT_NE(mesh, nullptr);

            // Test multiple slicing configurations
            std::vector<SliceConfig> configs = {
                create_config(0.1, 0.1),  // High quality
                create_config(0.2, 0.2),  // Standard
                create_config(0.3, 0.3),  // Fast
            };

            for (const auto& config : configs) {
                auto slice_result = engine_->slice_mesh(mesh, config);
                // Result should be automatically cleaned up
            }

            log_memory_snapshot("After " + scenario.name + " slicing");
        }

        memory_detector_->stop_leak_detection();
        auto leaks = memory_detector_->get_leak_details();

        std::cout << "Slicing engine leaks detected: " << leaks.size() << "\n";

        // Slicing engine should have minimal memory leaks
        EXPECT_LE(leaks.size(), 3);
    }

    // G-code generation memory leak test
    TEST_F(ComprehensiveMemoryLeakDetection, GCodeGenerationMemoryLeak) {
        std::cout << "\n=== G-CODE GENERATION MEMORY LEAK TEST ===\n";
        log_memory_snapshot("Initial State");

        memory_detector_->start_leak_detection();

        auto mesh = create_test_mesh(5000, 10000);
        ASSERT_NE(mesh, nullptr);

        // Generate G-code multiple times with different configurations
        for (int i = 0; i < 50; ++i) {
            SliceConfig config;
            config.layer_height = 0.1 + (i % 5) * 0.05;
            config.infill_density = 0.1 + (i % 4) * 0.2;
            config.wall_count = 1 + (i % 4);

            std::string gcode = generator_->generate_gcode(mesh, config);
            EXPECT_FALSE(gcode.empty());
        }

        memory_detector_->stop_leak_detection();
        auto leaks = memory_detector_->get_leak_details();

        log_memory_snapshot("After G-code generation");
        std::cout << "G-code generation leaks detected: " << leaks.size() << "\n";

        EXPECT_LE(leaks.size(), 2); // G-code generation should have minimal leaks
    }

    // Memory pool efficiency test
    TEST_F(ComprehensiveMemoryLeakDetection, MemoryPoolEfficiency) {
        std::cout << "\n=== MEMORY POOL EFFICIENCY TEST ===\n";
        log_memory_snapshot("Initial State");

        // Test memory pool allocation patterns
        const int allocations = 1000;
        std::vector<void*> pool_allocations;

        // Allocate from memory pool
        for (int i = 0; i < allocations; ++i) {
            size_t size = 64 + (i % 10) * 64; // Varying sizes from 64 to 640 bytes
            void* ptr = memory_pool_->allocate(size);
            ASSERT_NE(ptr, nullptr);
            pool_allocations.push_back(ptr);
        }

        log_memory_snapshot("After pool allocations");

        // Deallocate all allocations
        for (void* ptr : pool_allocations) {
            memory_pool_->deallocate(ptr);
        }
        pool_allocations.clear();

        log_memory_snapshot("After pool deallocations");

        // Test pool reuse
        for (int i = 0; i < allocations; ++i) {
            size_t size = 64 + (i % 10) * 64;
            void* ptr = memory_pool_->allocate(size);
            ASSERT_NE(ptr, nullptr);
            pool_allocations.push_back(ptr);
        }

        log_memory_snapshot("After pool reuse");

        // Final cleanup
        for (void* ptr : pool_allocations) {
            memory_pool_->deallocate(ptr);
        }

        log_memory_snapshot("After final cleanup");

        // Memory pool should be efficient with minimal fragmentation
        size_t pool_efficiency = memory_pool_->get_efficiency();
        std::cout << "Memory pool efficiency: " << pool_efficiency << "%\n";

        EXPECT_GT(pool_efficiency, 80); // Should be at least 80% efficient
    }

    // Concurrent operations memory test
    TEST_F(ComprehensiveMemoryLeakDetection, ConcurrentOperationsMemory) {
        std::cout << "\n=== CONCURRENT OPERATIONS MEMORY TEST ===\n";
        log_memory_snapshot("Initial State");

        const int thread_count = 4;
        const int operations_per_thread = 25;
        std::vector<std::thread> threads;
        std::atomic<int> successful_operations{0};
        std::atomic<size_t> thread_memory_usage{0};

        memory_detector_->start_leak_detection();

        auto worker = [&](int thread_id) {
            size_t thread_initial = get_current_memory_usage();
            size_t peak_memory = thread_initial;

            for (int i = 0; i < operations_per_thread; ++i) {
                try {
                    // Create mesh
                    auto mesh = create_test_mesh(2000, 4000);

                    // Slice mesh
                    SliceConfig config;
                    config.layer_height = 0.2;
                    auto slice_result = engine_->slice_mesh(mesh, config);

                    // Generate G-code
                    std::string gcode = generator_->generate_gcode(mesh, config);

                    successful_operations++;

                    // Check memory usage
                    size_t current_memory = get_current_memory_usage();
                    if (current_memory > peak_memory) {
                        peak_memory = current_memory;
                    }

                    // Small delay to allow interleaving
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));

                } catch (const std::exception& e) {
                    std::cout << "Thread " << thread_id << " operation " << i << " failed: " << e.what() << "\n";
                }
            }

            size_t thread_final = get_current_memory_usage();
            thread_memory_usage += (peak_memory - thread_initial);
        };

        // Start threads
        for (int i = 0; i < thread_count; ++i) {
            threads.emplace_back(worker, i);
        }

        // Wait for completion
        for (auto& thread : threads) {
            thread.join();
        }

        memory_detector_->stop_leak_detection();
        log_memory_snapshot("After concurrent operations");

        auto leaks = memory_detector_->get_leak_details();

        std::cout << "Successful operations: " << successful_operations.load() << "/" << (thread_count * operations_per_thread) << "\n";
        std::cout << "Average thread memory growth: " << thread_memory_usage.load() / thread_count / (1024) << " KB\n";
        std::cout << "Concurrent operation leaks: " << leaks.size() << "\n";

        EXPECT_EQ(successful_operations.load(), thread_count * operations_per_thread);
        EXPECT_LE(leaks.size(), 5); // Allow minimal leaks in concurrent operations
    }

    // Long-running stability test
    TEST_F(ComprehensiveMemoryLeakDetection, LongRunningStability) {
        std::cout << "\n=== LONG-RUNNING STABILITY TEST ===\n";
        log_memory_snapshot("Initial State");

        const int iterations = 1000;
        auto start_time = std::chrono::high_resolution_clock::now();

        memory_detector_->start_leak_detection();

        for (int i = 0; i < iterations; ++i) {
            if (i % 100 == 0) {
                std::cout << "Iteration " << i << "/" << iterations << "\n";
                log_memory_snapshot("Iteration " + std::to_string(i));
            }

            // Perform a complete workflow
            auto mesh = create_test_mesh(1000 + i % 4000, 2000 + i % 8000);

            SliceConfig config;
            config.layer_height = 0.1 + (i % 20) * 0.01;
            auto slice_result = engine_->slice_mesh(mesh, config);

            std::string gcode = generator_->generate_gcode(mesh, config);

            // Simulate file I/O
            std::string filename = "temp_gcode_" + std::to_string(i) + ".gcode";
            std::ofstream file(filename);
            file << gcode;
            file.close();
            std::filesystem::remove(filename);
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);

        memory_detector_->stop_leak_detection();
        log_memory_snapshot("After long-running test");

        auto leaks = memory_detector_->get_leak_details();

        std::cout << "Long-running test completed in " << duration.count() << " seconds\n";
        std::cout << "Memory leaks detected: " << leaks.size() << "\n";

        // Long-running test should be stable
        EXPECT_LT(duration.count(), 300); // Should complete in under 5 minutes
        EXPECT_LE(leaks.size(), 10); // Allow minimal memory growth over long run
    }

    // Edge case memory handling test
    TEST_F(ComprehensiveMemoryLeakDetection, EdgeCaseMemoryHandling) {
        std::cout << "\n=== EDGE CASE MEMORY HANDLING TEST ===\n";
        log_memory_snapshot("Initial State");

        // Test 1: Empty operations
        {
            auto empty_mesh = std::make_shared<Mesh>();
            auto slice_result = engine_->slice_mesh(empty_mesh, SliceConfig());
            // Should handle empty mesh gracefully
        }

        // Test 2: Very large allocations
        {
            try {
                auto large_mesh = create_test_mesh(1000000, 2000000); // 1M vertices
                // Should either succeed or fail gracefully
            } catch (const std::bad_alloc&) {
                std::cout << "Large allocation failed gracefully (expected)\n";
            }
        }

        // Test 3: Rapid allocation/deallocation cycles
        {
            for (int i = 0; i < 1000; ++i) {
                auto mesh = create_test_mesh(100, 200);
                auto slice_result = engine_->slice_mesh(mesh, SliceConfig());
                // Rapid cycles should not cause memory fragmentation
            }
        }

        // Test 4: Memory exhaustion recovery
        {
            std::vector<std::shared_ptr<Mesh>> meshes;
            try {
                // Keep allocating until memory is exhausted
                for (int i = 0; i < 10000; ++i) {
                    meshes.push_back(create_test_mesh(10000, 20000));
                }
            } catch (const std::bad_alloc&) {
                std::cout << "Memory exhaustion test: allocation stopped at " << meshes.size() << " meshes\n";
                meshes.clear(); // Clean up
            }
        }

        log_memory_snapshot("After edge case tests");

        // System should recover from edge cases
        size_t current_memory = get_current_memory_usage();
        size_t memory_increase = current_memory - initial_memory_;

        std::cout << "Memory increase after edge cases: " << memory_increase / (1024 * 1024) << " MB\n";

        EXPECT_LT(memory_increase, 50 * 1024 * 1024); // Should recover to within 50MB of initial
    }

    // Memory fragmentation test
    TEST_F(ComprehensiveMemoryLeakDetection, MemoryFragmentation) {
        std::cout << "\n=== MEMORY FRAGMENTATION TEST ===\n";
        log_memory_snapshot("Initial State");

        std::vector<void*> allocations;
        std::vector<size_t> allocation_sizes;

        // Create fragmented allocation pattern
        for (int i = 0; i < 100; ++i) {
            size_t size = 1024 + (i % 10) * 512; // Varying sizes
            void* ptr = malloc(size);
            ASSERT_NE(ptr, nullptr);
            allocations.push_back(ptr);
            allocation_sizes.push_back(size);
        }

        log_memory_snapshot("After fragmented allocations");

        // Deallocate every other allocation to create fragmentation
        for (size_t i = 0; i < allocations.size(); i += 2) {
            free(allocations[i]);
            allocations[i] = nullptr;
        }

        log_memory_snapshot("After creating fragmentation");

        // Try to allocate larger blocks (should work if fragmentation is managed well)
        bool large_allocation_success = true;
        for (int i = 0; i < 10; ++i) {
            void* large_ptr = malloc(50 * 1024); // 50KB allocations
            if (large_ptr) {
                allocations.push_back(large_ptr);
                allocation_sizes.push_back(50 * 1024);
            } else {
                large_allocation_success = false;
                break;
            }
        }

        log_memory_snapshot("After large allocations");

        // Clean up all allocations
        for (void* ptr : allocations) {
            if (ptr) {
                free(ptr);
            }
        }

        std::cout << "Large allocation success: " << (large_allocation_success ? "YES" : "NO") << "\n";

        // System should handle fragmentation reasonably well
        EXPECT_TRUE(large_allocation_success);
    }

    // Helper function to create slice config
    SliceConfig create_config(double layer_height, double infill_density) {
        SliceConfig config;
        config.layer_height = layer_height;
        config.infill_density = infill_density;
        config.nozzle_diameter = 0.4;
        config.print_speed = 60.0;
        config.wall_count = 2;
        return config;
    }

} // anonymous namespace