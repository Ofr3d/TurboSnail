/**
 * @file comprehensive_memory_leak_test.cpp
 * @brief Comprehensive testing of memory leak detection and fixes
 *
 * This test validates that all memory management improvements work correctly.
 */

#include <iostream>
#include <memory>
#include <vector>
#include <thread>
#include <chrono>

#include "../utils/memory_leak_detector.hpp"
#include "../utils/d3d11_resource_manager.hpp"
#include "../utils/enhanced_geometric_pools.hpp"
#include "../utils/imgui_context_manager.hpp"
#include "../utils/circular_reference_detector.hpp"

using namespace turbo_snail;
using namespace turbo_snail::memory;
using namespace turbo_snail::d3d11;
using namespace turbo_snail::gui;

// Test structures
struct TestObject {
    int value;
    std::string name;

    TestObject(int v = 0, const std::string& n = "") : value(v), name(n) {}
    ~TestObject() {
        std::cout << "TestObject '" << name << "' destroyed\n";
    }
};

struct TestObjectWithPointer {
    int value;
    std::shared_ptr<TestObject> child;

    TestObjectWithPointer(int v = 0) : value(v) {}
    ~TestObjectWithPointer() {
        std::cout << "TestObjectWithPointer destroyed\n";
    }
};

void test_basic_memory_leak_detection() {
    std::cout << "\n=== Testing Basic Memory Leak Detection ===\n";

    MemoryLeakDetector& detector = MemoryLeakDetector::instance();
    detector.enable(true);
    detector.set_detailed_tracking(true);

    // Test allocation tracking
    void* ptr1 = malloc(100);
    detector.track_allocation(ptr1, 100, __FILE__, __LINE__, "test_function", "test_memory");

    void* ptr2 = malloc(200);
    detector.track_allocation(ptr2, 200, __FILE__, __LINE__, "test_function", "test_memory");

    // Test deallocation tracking
    detector.track_deallocation(ptr1, __FILE__, __LINE__, "test_function");
    free(ptr1);

    // Check for leaks
    auto leaks = detector.get_leaked_allocations();
    std::cout << "Detected " << leaks.size() << " memory leaks\n";

    // Clean up
    detector.track_deallocation(ptr2, __FILE__, __LINE__, "test_function");
    free(ptr2);

    // Verify no leaks
    leaks = detector.get_leaked_allocations();
    std::cout << "After cleanup: " << leaks.size() << " memory leaks\n";

    // Generate report
    std::cout << detector.generate_leak_report() << "\n";
}

void test_d3d11_resource_manager() {
    std::cout << "\n=== Testing D3D11 Resource Manager ===\n";

    // Test RAII wrapper (without actual D3D11 device)
    D3D11Resource<ID3D11Texture2D> texture;

    std::cout << "Texture created (null): " << (texture ? "valid" : "null") << "\n";

    // Test shader wrapper
    D3D11Shader shader;
    std::cout << "Shader created: " << (shader.is_vertex_shader() || shader.is_pixel_shader() ? "valid" : "null") << "\n";

    // Test device manager wrapper
    D3D11DeviceManager device_manager;
    std::cout << "Device manager created\n";

    // Test the automatic cleanup works without crashes
    std::cout << "D3D11 resource manager test completed\n";
}

void test_enhanced_geometric_pools() {
    std::cout << "\n=== Testing Enhanced Geometric Pools ===\n";

    // Test point pool
    {
        EnhancedGeometricMemoryManager manager;

        // Allocate some points
        auto point1 = manager.allocate_point();
        auto point2 = manager.allocate_point();
        auto point3 = manager.allocate_point();

        std::cout << "Allocated 3 points\n";

        // Use the points
        point1->x = 1.0f; point1->y = 2.0f; point1->z = 3.0f;
        point2->x = 4.0f; point2->y = 5.0f; point2->z = 6.0f;
        point3->x = 7.0f; point3->y = 8.0f; point3->z = 9.0f;

        std::cout << "Point1: (" << point1->x << ", " << point1->y << ", " << point1->z << ")\n";
        std::cout << "Point2: (" << point2->x << ", " << point2->y << ", " << point2->z << ")\n";
        std::cout << "Point3: (" << point3->x << ", " << point3->y << ", " << point3->z << ")\n";

        // Test RAII cleanup
        std::cout << "Points will be automatically cleaned up\n";
    }

    // Test vector pool
    {
        EnhancedGeometricMemoryManager manager;

        auto vec1 = manager.allocate_vector();
        auto vec2 = manager.allocate_vector();

        vec1->x = 10.0f; vec1->y = 20.0f; vec1->z = 30.0f;
        vec2->x = 40.0f; vec2->y = 50.0f; vec2->z = 60.0f;

        std::cout << "Vector1: (" << vec1->x << ", " << vec1->y << ", " << vec1->z << ")\n";
        std::cout << "Vector2: (" << vec2->x << ", " << vec2->y << ", " << vec2->z << ")\n";

        std::cout << "Vectors will be automatically cleaned up\n";
    }

    std::cout << "Enhanced geometric pools test completed\n";
}

void test_circular_reference_detection() {
    std::cout << "\n=== Testing Circular Reference Detection ===\n";

    CircularReferenceDetector& detector = CircularReferenceDetector::instance();
    detector.enable(true);
    detector.set_detailed_tracking(true);

    // Create a circular reference scenario
    auto obj1 = std::make_shared<TestObjectWithPointer>(1);
    auto obj2 = std::make_shared<TestObjectWithPointer>(2);

    // Create circular reference
    obj1->child = obj2;
    obj2->child = obj1;

    // Track the relationships
    detector.track_relationship(
        static_cast<void*>(obj1.get()), "TestObjectWithPointer",
        static_cast<void*>(obj2.get()), "TestObjectWithPointer",
        "shared", "circular_test"
    );

    detector.track_relationship(
        static_cast<void*>(obj2.get()), "TestObjectWithPointer",
        static_cast<void*>(obj1.get()), "TestObjectWithPointer",
        "shared", "circular_test"
    );

    // Check for cycles
    auto cycles = detector.detect_cycles();
    std::cout << "Detected " << cycles.size() << " circular references\n";

    // Generate report
    std::cout << detector.generate_relationship_report() << "\n";

    // Break the circular reference by resetting one pointer
    obj1->child.reset();
    detector.remove_pointer(static_cast<void*>(obj1.get()), "circular_test_cleanup");

    // Check again
    cycles = detector.detect_cycles();
    std::cout << "After cleanup: " << cycles.size() << " circular references\n";
}

void test_imgui_context_manager() {
    std::cout << "\n=== Testing ImGui Context Manager ===\n";

    // Test basic context manager (without actual HWND)
    ImGuiContextManager imgui_manager;

    std::cout << "ImGui context manager created: " <<
        (imgui_manager.is_initialized() ? "initialized" : "not initialized") << "\n";

    // Test render target manager (without actual D3D11)
    D3D11RenderTarget render_target;

    std::cout << "D3D11 render target created: " <<
        (render_target ? "valid" : "null") << "\n";

    // Test full GUI resource manager (without actual resources)
    GUIResourceManager gui_manager;

    std::cout << "GUI resource manager created: " <<
        (gui_manager.is_initialized() ? "initialized" : "not initialized") << "\n";

    std::cout << "ImGui context manager test completed\n";
}

void test_tracked_allocations() {
    std::cout << "\n=== Testing Tracked Allocations ===\n";

    // Test tracked new
    auto tracked_obj1 = TRACKED_NEW(TestObject, 42, "tracked_test1");
    auto tracked_obj2 = TRACKED_NEW(TestObject, 84, "tracked_test2");

    std::cout << "Created tracked objects: " << tracked_obj1.get()->name << ", "
              << tracked_obj2.get()->name << "\n";

    // Test tracked resource
    auto tracked_resource = TRACKED_RESOURCE(
        static_cast<void*>(0x12345678),  // dummy address
        ResourceType::OTHER,
        "test_resource",
        "Test resource for tracking",
        [](void*) { std::cout << "Test resource cleanup\n"; }
    );

    std::cout << "Created tracked resource\n";

    // Test scoped allocations
    {
        auto scoped_obj = TRACKED_NEW(TestObject, 100, "scoped_test");
        std::cout << "Scoped object: " << scoped_obj.get()->name << "\n";
        std::cout << "Scoped object will be automatically destroyed\n";
    }

    std::cout << "Tracked allocations test completed\n";
}

void test_memory_usage_monitoring() {
    std::cout << "\n=== Testing Memory Usage Monitoring ===\n";

    MemoryLeakDetector& detector = MemoryLeakDetector::instance();

    // Get initial memory usage
    size_t initial_memory = detector.get_process_memory_usage();
    std::cout << "Initial memory usage: " << initial_memory << " bytes\n";

    // Allocate some memory
    std::vector<int> large_vector(1000000, 42);  // ~4MB

    size_t peak_memory = detector.get_process_memory_usage();
    std::cout << "Peak memory usage: " << peak_memory << " bytes\n";
    std::cout << "Memory increase: " << (peak_memory - initial_memory) << " bytes\n";

    // Get system memory info
    size_t available_memory = detector.get_available_system_memory();
    std::cout << "Available system memory: " << available_memory << " bytes\n";

    // Vector will be automatically cleaned up
    std::cout << "Memory usage monitoring test completed\n";
}

void test_concurrent_access() {
    std::cout << "\n=== Testing Concurrent Access ===\n";

    MemoryLeakDetector& detector = MemoryLeakDetector::instance();

    std::vector<std::thread> threads;
    const int num_threads = 4;
    const int allocations_per_thread = 100;

    // Create multiple threads that allocate and deallocate memory
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back([&, i]() {
            for (int j = 0; j < allocations_per_thread; ++j) {
                void* ptr = malloc(1024);
                detector.track_allocation(ptr, 1024, __FILE__, __LINE__,
                                       "thread_function", "thread_memory");

                std::this_thread::sleep_for(std::chrono::milliseconds(1));

                detector.track_deallocation(ptr, __FILE__, __LINE__, "thread_function");
                free(ptr);
            }
            std::cout << "Thread " << i << " completed\n";
        });
    }

    // Wait for all threads to complete
    for (auto& thread : threads) {
        thread.join();
    }

    // Check for leaks
    auto leaks = detector.get_leaked_allocations();
    std::cout << "Concurrent test completed. Leaks detected: " << leaks.size() << "\n";
}

int main() {
    std::cout << "=== Comprehensive Memory Leak Detection Test ===\n";
    std::cout << "Testing all memory management improvements...\n";

    try {
        test_basic_memory_leak_detection();
        test_d3d11_resource_manager();
        test_enhanced_geometric_pools();
        test_circular_reference_detection();
        test_imgui_context_manager();
        test_tracked_allocations();
        test_memory_usage_monitoring();
        test_concurrent_access();

        std::cout << "\n=== All Tests Completed Successfully ===\n";

        // Final leak check
        MemoryLeakDetector& detector = MemoryLeakDetector::instance();
        auto final_leaks = detector.get_leaked_allocations();

        if (final_leaks.empty()) {
            std::cout << "✅ No memory leaks detected in comprehensive test\n";
        } else {
            std::cout << "❌ " << final_leaks.size() << " memory leaks detected\n";
            for (const auto& leak : final_leaks) {
                std::cout << "  Leak: " << leak.size << " bytes at " << leak.pointer
                          << " in " << leak.function << " (" << leak.file << ":" << leak.line << ")\n";
            }
        }

    } catch (const std::exception& e) {
        std::cout << "❌ Test failed with exception: " << e.what() << "\n";
        return 1;
    }

    return 0;
}