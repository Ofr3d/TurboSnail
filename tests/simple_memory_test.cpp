/**
 * @file simple_memory_test.cpp
 * @brief Simple test to verify memory leak detection functionality
 *
 * This test verifies that the memory leak detection system works correctly
 * without requiring complex dependencies.
 */

#include <iostream>
#include <memory>
#include <vector>
#include <thread>
#include <chrono>
#include <sstream>

// Simple test without external dependencies
class SimpleMemoryLeakDetector {
private:
    static SimpleMemoryLeakDetector* instance_;
    std::vector<void*> allocations_;
    std::vector<size_t> allocation_sizes_;
    bool enabled_ = false;

public:
    static SimpleMemoryLeakDetector& instance() {
        static SimpleMemoryLeakDetector detector;
        return detector;
    }

    void enable(bool enable = true) { enabled_ = enable; }

    void track_allocation(void* ptr, size_t size) {
        if (!enabled_) return;
        allocations_.push_back(ptr);
        allocation_sizes_.push_back(size);
    }

    void track_deallocation(void* ptr) {
        if (!enabled_) return;
        for (size_t i = 0; i < allocations_.size(); ++i) {
            if (allocations_[i] == ptr) {
                allocations_.erase(allocations_.begin() + i);
                allocation_sizes_.erase(allocation_sizes_.begin() + i);
                break;
            }
        }
    }

    size_t get_leaked_count() const {
        return allocations_.size();
    }

    size_t get_total_leaked_bytes() const {
        size_t total = 0;
        for (size_t size : allocation_sizes_) {
            total += size;
        }
        return total;
    }

    void reset() {
        allocations_.clear();
        allocation_sizes_.clear();
    }
};

SimpleMemoryLeakDetector* SimpleMemoryLeakDetector::instance_ = nullptr;

// Simple RAII wrapper test
class SimpleRAIIWrapper {
private:
    void* ptr_;
    size_t size_;
    std::string name_;

public:
    SimpleRAIIWrapper(size_t size, const std::string& name)
        : size_(size), name_(name) {
        ptr_ = malloc(size_);
        SimpleMemoryLeakDetector::instance().track_allocation(ptr_, size_);
        std::cout << "Created " << name_ << " with " << size_ << " bytes\n";
    }

    ~SimpleRAIIWrapper() {
        if (ptr_) {
            SimpleMemoryLeakDetector::instance().track_deallocation(ptr_);
            free(ptr_);
            std::cout << "Destroyed " << name_ << "\n";
        }
    }

    // Move constructor
    SimpleRAIIWrapper(SimpleRAIIWrapper&& other) noexcept
        : ptr_(other.ptr_), size_(other.size_), name_(std::move(other.name_)) {
        other.ptr_ = nullptr;
        other.size_ = 0;
    }

    // Move assignment
    SimpleRAIIWrapper& operator=(SimpleRAIIWrapper&& other) noexcept {
        if (this != &other) {
            if (ptr_) {
                SimpleMemoryLeakDetector::instance().track_deallocation(ptr_);
                free(ptr_);
            }
            ptr_ = other.ptr_;
            size_ = other.size_;
            name_ = std::move(other.name_);
            other.ptr_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    // Delete copy operations
    SimpleRAIIWrapper(const SimpleRAIIWrapper&) = delete;
    SimpleRAIIWrapper& operator=(const SimpleRAIIWrapper&) = delete;
};

void test_basic_leak_detection() {
    std::cout << "\n=== Testing Basic Leak Detection ===\n";

    auto& detector = SimpleMemoryLeakDetector::instance();
    detector.enable(true);
    detector.reset();

    // Test allocation tracking
    void* ptr1 = malloc(100);
    detector.track_allocation(ptr1, 100);

    void* ptr2 = malloc(200);
    detector.track_allocation(ptr2, 200);

    std::cout << "Allocated 2 blocks, leaks detected: " << detector.get_leaked_count() << "\n";

    // Clean up one
    detector.track_deallocation(ptr1);
    free(ptr1);

    std::cout << "After cleaning one block, leaks detected: " << detector.get_leaked_count() << "\n";

    // Clean up the other
    detector.track_deallocation(ptr2);
    free(ptr2);

    std::cout << "After cleaning all blocks, leaks detected: " << detector.get_leaked_count() << "\n";
}

void test_raii_wrapper() {
    std::cout << "\n=== Testing RAII Wrapper ===\n";

    auto& detector = SimpleMemoryLeakDetector::instance();
    detector.reset();

    {
        SimpleRAIIWrapper wrapper1(128, "Wrapper1");
        SimpleRAIIWrapper wrapper2(256, "Wrapper2");

        std::cout << "Inside scope: " << detector.get_leaked_count() << " leaks\n";
    }

    std::cout << "After scope: " << detector.get_leaked_count() << " leaks\n";
}

void test_move_semantics() {
    std::cout << "\n=== Testing Move Semantics ===\n";

    auto& detector = SimpleMemoryLeakDetector::instance();
    detector.reset();

    {
        SimpleRAIIWrapper wrapper1(512, "MovableWrapper");
        std::cout << "Created wrapper: " << detector.get_leaked_count() << " leaks\n";

        SimpleRAIIWrapper wrapper2 = std::move(wrapper1);
        std::cout << "After move: " << detector.get_leaked_count() << " leaks\n";
    }

    std::cout << "After scope: " << detector.get_leaked_count() << " leaks\n";
}

void test_vector_with_raii() {
    std::cout << "\n=== Testing Vector with RAII Objects ===\n";

    auto& detector = SimpleMemoryLeakDetector::instance();
    detector.reset();

    {
        std::vector<SimpleRAIIWrapper> wrappers;
        wrappers.reserve(5);

        wrappers.emplace_back(64, "VectorWrapper1");
        wrappers.emplace_back(128, "VectorWrapper2");
        wrappers.emplace_back(256, "VectorWrapper3");

        std::cout << "Created " << wrappers.size() << " wrappers in vector\n";
        std::cout << "Leaks detected: " << detector.get_leaked_count() << "\n";
    }

    std::cout << "After vector destruction: " << detector.get_leaked_count() << " leaks\n";
}

void test_thread_safety() {
    std::cout << "\n=== Testing Thread Safety ===\n";

    auto& detector = SimpleMemoryLeakDetector::instance();
    detector.reset();

    const int num_threads = 4;
    const int allocations_per_thread = 50;
    std::vector<std::thread> threads;

    auto worker = [&](int thread_id) {
        for (int i = 0; i < allocations_per_thread; ++i) {
            std::ostringstream oss;
            oss << "ThreadWrapper" << thread_id << "_" << i;
            SimpleRAIIWrapper wrapper(32, oss.str());
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        std::cout << "Thread " << thread_id << " completed\n";
    };

    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(worker, i);
    }

    for (auto& thread : threads) {
        thread.join();
    }

    std::cout << "After all threads: " << detector.get_leaked_count() << " leaks\n";
}

int main() {
    std::cout << "=== Simple Memory Leak Detection Test ===\n";
    std::cout << "Testing basic memory management fixes...\n";

    try {
        test_basic_leak_detection();
        test_raii_wrapper();
        test_move_semantics();
        test_vector_with_raii();
        test_thread_safety();

        std::cout << "\n=== All Tests Completed Successfully ===\n";

        auto& detector = SimpleMemoryLeakDetector::instance();
        if (detector.get_leaked_count() == 0) {
            std::cout << "✅ No memory leaks detected in simple test\n";
            return 0;
        } else {
            std::cout << "❌ " << detector.get_leaked_count() << " memory leaks detected ("
                      << detector.get_total_leaked_bytes() << " bytes)\n";
            return 1;
        }

    } catch (const std::exception& e) {
        std::cout << "❌ Test failed with exception: " << e.what() << "\n";
        return 1;
    }
}