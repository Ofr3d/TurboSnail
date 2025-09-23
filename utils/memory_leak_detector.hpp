/**
 * @file memory_leak_detector.hpp
 * @brief Comprehensive memory leak detection and monitoring system for TurboSnail
 *
 * This system provides runtime memory leak detection, resource tracking, and
 * performance monitoring for all memory allocations in the application.
 */

#pragma once

#include <memory>
#include <vector>
#include <unordered_map>
#include <string>
#include <chrono>
#include <mutex>
#include <fstream>
#include <sstream>
#include <functional>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#else
#include <unistd.h>
#include <sys/resource.h>
#endif

namespace turbo_snail {
namespace memory {

/**
 * @brief Memory allocation tracking information
 */
struct AllocationInfo {
    void* pointer = nullptr;
    size_t size = 0;
    std::string file;
    int line = 0;
    std::string function;
    std::string type;
    std::chrono::steady_clock::time_point timestamp;
    bool is_freed = false;
    std::chrono::steady_clock::time_point freed_time;

    AllocationInfo() = default;
    AllocationInfo(void* ptr, size_t sz, const std::string& f, int l,
                   const std::string& func, const std::string& t)
        : pointer(ptr), size(sz), file(f), line(l), function(func), type(t),
          timestamp(std::chrono::steady_clock::now()) {}
};

/**
 * @brief Memory leak statistics
 */
struct MemoryLeakStats {
    size_t total_allocations = 0;
    size_t total_deallocations = 0;
    size_t current_allocations = 0;
    size_t leaked_bytes = 0;
    size_t peak_memory_usage = 0;
    double allocation_rate = 0.0;
    double deallocation_rate = 0.0;
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point last_update;

    MemoryLeakStats() : start_time(std::chrono::steady_clock::now()) {}
};

/**
 * @brief Resource type enumeration for tracking different resource types
 */
enum class ResourceType {
    CPU_MEMORY,
    GPU_MEMORY,
    D3D11_RESOURCE,
    IMGUI_CONTEXT,
    MESH_DATA,
    GEOMETRY_POOL,
    THREAD_POOL,
    FILE_HANDLE,
    NETWORK_SOCKET,
    OTHER
};

/**
 * @brief Resource tracking information
 */
struct ResourceInfo {
    void* handle = nullptr;
    ResourceType type = ResourceType::OTHER;
    std::string name;
    std::string description;
    std::chrono::steady_clock::time_point creation_time;
    std::chrono::steady_clock::time_point last_access;
    uint64_t access_count = 0;
    bool is_active = true;
    std::function<void(void*)> cleanup_function;

    ResourceInfo(void* h, ResourceType t, const std::string& n,
                const std::string& desc, std::function<void(void*)> cleanup)
        : handle(h), type(t), name(n), description(desc),
          creation_time(std::chrono::steady_clock::now()),
          last_access(std::chrono::steady_clock::now()),
          cleanup_function(cleanup) {}
};

/**
 * @brief Comprehensive memory leak detection system
 */
class MemoryLeakDetector {
private:
    static MemoryLeakDetector* instance_;
    std::mutex mutex_;
    std::unordered_map<void*, AllocationInfo> allocations_;
    std::unordered_map<void*, ResourceInfo> resources_;
    MemoryLeakStats stats_;
    bool enabled_ = false;
    bool detailed_tracking_ = false;
    std::ofstream log_file_;
    std::string log_filename_;

    // Private constructor for singleton pattern
    MemoryLeakDetector();

public:
    static MemoryLeakDetector& instance();

    // Configuration
    void enable(bool enable = true);
    void set_detailed_tracking(bool detailed);
    void set_log_file(const std::string& filename);

    // Memory allocation tracking
    void track_allocation(void* ptr, size_t size, const std::string& file,
                         int line, const std::string& function, const std::string& type = "memory");
    void track_deallocation(void* ptr, const std::string& file, int line,
                           const std::string& function);

    // Resource tracking
    void track_resource(void* handle, ResourceType type, const std::string& name,
                       const std::string& description, std::function<void(void*)> cleanup);
    void release_resource(void* handle, const std::string& reason = "manual_release");
    void access_resource(void* handle);

    // D3D11 resource tracking helpers
    void track_d3d11_resource(void* resource, const std::string& type,
                              const std::string& name, std::function<void(void*)> release_func);
    void release_d3d11_resource(void* resource);

    // GPU memory tracking
    void track_gpu_allocation(void* ptr, size_t size, const std::string& purpose);
    void track_gpu_deallocation(void* ptr);

    // Statistics and reporting
    MemoryLeakStats get_statistics() const;
    std::string generate_leak_report() const;
    std::string generate_resource_report() const;
    std::vector<AllocationInfo> get_leaked_allocations() const;
    std::vector<ResourceInfo> get_active_resources() const;

    // Memory usage monitoring
    size_t get_process_memory_usage() const;
    size_t get_available_system_memory() const;
    double get_memory_fragmentation() const;

    // Leak detection
    bool detect_memory_leaks() const;
    bool detect_resource_leaks() const;
    std::vector<std::string> get_leak_warnings() const;

    // Cleanup and validation
    void force_cleanup(const std::string& reason = "force_cleanup");
    bool validate_memory_integrity() const;
    void reset_statistics();

    // Logging and debugging
    void log_memory_operation(const std::string& operation, void* ptr, size_t size);
    void dump_memory_state() const;
    void enable_real_time_monitoring(bool enable);

private:
    // Internal helper methods
    void update_statistics();
    void write_log(const std::string& message);
    std::string resource_type_to_string(ResourceType type) const;
    std::string format_memory_size(size_t bytes) const;
    void check_system_memory_pressure();
    void cleanup_inactive_resources();
    void perform_leak_detection();

    // Platform-specific memory utilities
    size_t get_working_set_size() const;
    size_t get_private_bytes() const;
    size_t get_virtual_memory_size() const;
};

// RAII wrappers for automatic tracking

/**
 * @brief RAII wrapper for memory allocations with leak tracking
 */
template<typename T>
class TrackedAllocation {
public:
    TrackedAllocation(T* ptr, const std::string& file, int line,
                     const std::string& function, const std::string& type = "memory")
        : ptr_(ptr) {
        MemoryLeakDetector::instance().track_allocation(
            static_cast<void*>(ptr), sizeof(T), file, line, function, type);
    }

    ~TrackedAllocation() {
        if (ptr_) {
            MemoryLeakDetector::instance().track_deallocation(
                static_cast<void*>(ptr_), __FILE__, __LINE__, __FUNCTION__);
            delete ptr_;
        }
    }

    T* get() const { return ptr_; }
    T* release() {
        T* temp = ptr_;
        ptr_ = nullptr;
        return temp;
    }

    // Delete copy operations
    TrackedAllocation(const TrackedAllocation&) = delete;
    TrackedAllocation& operator=(const TrackedAllocation&) = delete;

    // Allow move operations
    TrackedAllocation(TrackedAllocation&& other) noexcept : ptr_(other.ptr_) {
        other.ptr_ = nullptr;
    }

    TrackedAllocation& operator=(TrackedAllocation&& other) noexcept {
        if (this != &other) {
            if (ptr_) {
                MemoryLeakDetector::instance().track_deallocation(
                    static_cast<void*>(ptr_), __FILE__, __LINE__, __FUNCTION__);
                delete ptr_;
            }
            ptr_ = other.ptr_;
            other.ptr_ = nullptr;
        }
        return *this;
    }

private:
    T* ptr_;
};

/**
 * @brief RAII wrapper for resource tracking
 */
class TrackedResource {
public:
    TrackedResource(void* handle, ResourceType type, const std::string& name,
                   const std::string& description, std::function<void(void*)> cleanup)
        : handle_(handle) {
        MemoryLeakDetector::instance().track_resource(handle, type, name, description, cleanup);
    }

    ~TrackedResource() {
        if (handle_) {
            MemoryLeakDetector::instance().release_resource(handle_, "destructor");
        }
    }

    void* get() const { return handle_; }
    void* release() {
        void* temp = handle_;
        handle_ = nullptr;
        return temp;
    }

    void access() {
        if (handle_) {
            MemoryLeakDetector::instance().access_resource(handle_);
        }
    }

private:
    void* handle_;
};

// Convenience macros for automatic tracking
#define TRACKED_NEW(Type, ...) \
    TrackedAllocation<Type>(new Type(__VA_ARGS__), __FILE__, __LINE__, __FUNCTION__, #Type)

#define TRACKED_NEW_ARRAY(Type, size) \
    TrackedAllocation<Type[]>(new Type[size], __FILE__, __LINE__, __FUNCTION__, #Type "[]")

#define TRACKED_MALLOC(size, type) \
    TrackedAllocation<void>(malloc(size), __FILE__, __LINE__, __FUNCTION__, type)

#define TRACKED_RESOURCE(handle, type, name, desc, cleanup) \
    TrackedResource(handle, type, name, desc, cleanup)

// D3D11 resource tracking macros
#define TRACK_D3D11_RESOURCE(resource, type, name) \
    MemoryLeakDetector::instance().track_d3d11_resource( \
        static_cast<void*>(resource), type, name, \
        [resource](void*) { if (resource) resource->Release(); })

#define RELEASE_D3D11_RESOURCE(resource) \
    do { \
        if (resource) { \
            MemoryLeakDetector::instance().release_d3d11_resource(static_cast<void*>(resource)); \
            resource->Release(); \
            resource = nullptr; \
        } \
    } while(0)

} // namespace memory
} // namespace turbo_snail