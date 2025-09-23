/**
 * @file memory_leak_detector.cpp
 * @brief Implementation of comprehensive memory leak detection and monitoring system
 */

#include "memory_leak_detector.hpp"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <thread>

namespace turbo_snail {
namespace memory {

// Static instance initialization
MemoryLeakDetector* MemoryLeakDetector::instance_ = nullptr;

MemoryLeakDetector::MemoryLeakDetector() {
    enabled_ = false;
    detailed_tracking_ = false;
    log_filename_ = "memory_leak_detector.log";
}

MemoryLeakDetector& MemoryLeakDetector::instance() {
    if (!instance_) {
        instance_ = new MemoryLeakDetector();
    }
    return *instance_;
}

void MemoryLeakDetector::enable(bool enable) {
    std::lock_guard<std::mutex> lock(mutex_);
    enabled_ = enable;
    if (enable && !log_file_.is_open()) {
        log_file_.open(log_filename_, std::ios::app);
        write_log("Memory leak detector enabled");
    }
}

void MemoryLeakDetector::set_detailed_tracking(bool detailed) {
    std::lock_guard<std::mutex> lock(mutex_);
    detailed_tracking_ = detailed;
    write_log("Detailed tracking " + std::string(detailed ? "enabled" : "disabled"));
}

void MemoryLeakDetector::set_log_file(const std::string& filename) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (log_file_.is_open()) {
        log_file_.close();
    }
    log_filename_ = filename;
    log_file_.open(log_filename_, std::ios::app);
    write_log("Log file changed to: " + filename);
}

void MemoryLeakDetector::track_allocation(void* ptr, size_t size, const std::string& file,
                                          int line, const std::string& function, const std::string& type) {
    if (!enabled_ || !ptr) return;

    std::lock_guard<std::mutex> lock(mutex_);

    allocations_[ptr] = AllocationInfo(ptr, size, file, line, function, type);
    stats_.total_allocations++;
    stats_.current_allocations++;

    if (detailed_tracking_) {
        std::ostringstream msg;
        msg << "ALLOC: " << ptr << " (" << format_memory_size(size) << ") "
            << type << " at " << file << ":" << line << " in " << function;
        write_log(msg.str());
    }

    update_statistics();
}

void MemoryLeakDetector::track_deallocation(void* ptr, const std::string& file,
                                           int line, const std::string& function) {
    if (!enabled_ || !ptr) return;

    std::lock_guard<std::mutex> lock(mutex_);

    auto it = allocations_.find(ptr);
    if (it != allocations_.end()) {
        it->second.is_freed = true;
        it->second.freed_time = std::chrono::steady_clock::now();
        stats_.total_deallocations++;
        stats_.current_allocations--;

        if (detailed_tracking_) {
            std::ostringstream msg;
            msg << "FREE:  " << ptr << " (" << format_memory_size(it->second.size) << ") "
                << it->second.type << " at " << file << ":" << line << " in " << function;
            write_log(msg.str());
        }

        allocations_.erase(it);
        update_statistics();
    } else {
        std::ostringstream msg;
        msg << "WARNING: Attempt to free unknown pointer " << ptr
            << " at " << file << ":" << line << " in " << function;
        write_log(msg.str());
    }
}

void MemoryLeakDetector::track_resource(void* handle, ResourceType type, const std::string& name,
                                       const std::string& description, std::function<void(void*)> cleanup) {
    if (!enabled_ || !handle) return;

    std::lock_guard<std::mutex> lock(mutex_);

    resources_[handle] = ResourceInfo(handle, type, name, description, cleanup);

    if (detailed_tracking_) {
        std::ostringstream msg;
        msg << "RESOURCE: " << handle << " (" << resource_type_to_string(type) << ") "
            << name << " - " << description;
        write_log(msg.str());
    }
}

void MemoryLeakDetector::release_resource(void* handle, const std::string& reason) {
    if (!enabled_ || !handle) return;

    std::lock_guard<std::mutex> lock(mutex_);

    auto it = resources_.find(handle);
    if (it != resources_.end()) {
        if (it->second.cleanup_function) {
            try {
                it->second.cleanup_function(handle);
            } catch (const std::exception& e) {
                std::ostringstream msg;
                msg << "ERROR: Cleanup function failed for resource " << handle
                    << ": " << e.what();
                write_log(msg.str());
            }
        }

        if (detailed_tracking_) {
            std::ostringstream msg;
            msg << "RELEASE: " << handle << " (" << resource_type_to_string(it->second.type) << ") "
                << it->second.name << " - " << reason;
            write_log(msg.str());
        }

        resources_.erase(it);
    }
}

void MemoryLeakDetector::access_resource(void* handle) {
    if (!enabled_ || !handle) return;

    std::lock_guard<std::mutex> lock(mutex_);

    auto it = resources_.find(handle);
    if (it != resources_.end()) {
        it->second.last_access = std::chrono::steady_clock::now();
        it->second.access_count++;
    }
}

void MemoryLeakDetector::track_d3d11_resource(void* resource, const std::string& type,
                                             const std::string& name, std::function<void(void*)> release_func) {
    track_resource(resource, ResourceType::D3D11_RESOURCE, name,
                  "D3D11 " + type + ": " + name, release_func);
}

void MemoryLeakDetector::release_d3d11_resource(void* resource) {
    release_resource(resource, "D3D11 resource release");
}

void MemoryLeakDetector::track_gpu_allocation(void* ptr, size_t size, const std::string& purpose) {
    track_resource(ptr, ResourceType::GPU_MEMORY, purpose,
                  "GPU allocation: " + purpose + " (" + format_memory_size(size) + ")",
                  [ptr](void*) { /* GPU memory handled by GPU memory manager */ });
}

void MemoryLeakDetector::track_gpu_deallocation(void* ptr) {
    release_resource(ptr, "GPU deallocation");
}

MemoryLeakStats MemoryLeakDetector::get_statistics() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return stats_;
}

std::string MemoryLeakDetector::generate_leak_report() const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::ostringstream report;
    report << "=== Memory Leak Report ===\n";
    report << "Generated: " << std::chrono::system_clock::now().time_since_epoch().count() << "\n\n";

    report << "Statistics:\n";
    report << "  Total allocations: " << stats_.total_allocations << "\n";
    report << "  Total deallocations: " << stats_.total_deallocations << "\n";
    report << "  Current allocations: " << stats_.current_allocations << "\n";
    report << "  Peak memory usage: " << format_memory_size(stats_.peak_memory_usage) << "\n";
    report << "  Allocation rate: " << std::fixed << std::setprecision(2) << stats_.allocation_rate << " allocs/sec\n";
    report << "  Deallocation rate: " << std::fixed << std::setprecision(2) << stats_.deallocation_rate << " deallocs/sec\n\n";

    // Check for leaks
    size_t leaked_bytes = 0;
    std::vector<AllocationInfo> leaked_allocations;

    for (const auto& pair : allocations_) {
        if (!pair.second.is_freed) {
            leaked_bytes += pair.second.size;
            leaked_allocations.push_back(pair.second);
        }
    }

    report << "Leak Analysis:\n";
    report << "  Leaked allocations: " << leaked_allocations.size() << "\n";
    report << "  Leaked bytes: " << format_memory_size(leaked_bytes) << "\n\n";

    if (!leaked_allocations.empty()) {
        report << "Detailed Leaks:\n";
        for (const auto& leak : leaked_allocations) {
            auto age = std::chrono::steady_clock::now() - leak.timestamp;
            report << "  " << leak.pointer << " (" << format_memory_size(leak.size) << ") "
                   << leak.type << " at " << leak.file << ":" << leak.line
                   << " (age: " << std::chrono::duration_cast<std::chrono::seconds>(age).count() << "s)\n";
        }
    }

    return report.str();
}

std::string MemoryLeakDetector::generate_resource_report() const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::ostringstream report;
    report << "=== Resource Report ===\n";
    report << "Generated: " << std::chrono::system_clock::now().time_since_epoch().count() << "\n\n";

    report << "Active Resources: " << resources_.size() << "\n\n";

    // Group resources by type
    std::unordered_map<ResourceType, std::vector<ResourceInfo>> resources_by_type;
    for (const auto& pair : resources_) {
        resources_by_type[pair.second.type].push_back(pair.second);
    }

    for (const auto& type_pair : resources_by_type) {
        report << resource_type_to_string(type_pair.first) << " (" << type_pair.second.size() << "):\n";
        for (const auto& resource : type_pair.second) {
            auto age = std::chrono::steady_clock::now() - resource.creation_time;
            auto last_access = std::chrono::steady_clock::now() - resource.last_access;

            report << "  " << resource.handle << " - " << resource.name << "\n";
            report << "    Description: " << resource.description << "\n";
            report << "    Age: " << std::chrono::duration_cast<std::chrono::seconds>(age).count() << "s\n";
            report << "    Last access: " << std::chrono::duration_cast<std::chrono::seconds>(last_access).count() << "s ago\n";
            report << "    Access count: " << resource.access_count << "\n";
        }
        report << "\n";
    }

    return report.str();
}

std::vector<AllocationInfo> MemoryLeakDetector::get_leaked_allocations() const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<AllocationInfo> leaked;
    for (const auto& pair : allocations_) {
        if (!pair.second.is_freed) {
            leaked.push_back(pair.second);
        }
    }
    return leaked;
}

std::vector<ResourceInfo> MemoryLeakDetector::get_active_resources() const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<ResourceInfo> active;
    for (const auto& pair : resources_) {
        if (pair.second.is_active) {
            active.push_back(pair.second);
        }
    }
    return active;
}

size_t MemoryLeakDetector::get_process_memory_usage() const {
    return get_working_set_size();
}

size_t MemoryLeakDetector::get_available_system_memory() const {
#ifdef _WIN32
    MEMORYSTATUSEX memStatus;
    memStatus.dwLength = sizeof(MEMORYSTATUSEX);
    if (GlobalMemoryStatusEx(&memStatus)) {
        return memStatus.ullAvailPhys / (1024 * 1024); // Convert to MB
    }
#else
    long pages = sysconf(_SC_AVPHYS_PAGES);
    long page_size = sysconf(_SC_PAGE_SIZE);
    return (pages * page_size) / (1024 * 1024); // Convert to MB
#endif
    return 0;
}

double MemoryLeakDetector::get_memory_fragmentation() const {
    // Simple fragmentation estimation based on allocation patterns
    std::lock_guard<std::mutex> lock(mutex_);

    if (allocations_.size() < 2) return 0.0;

    std::vector<void*> addresses;
    for (const auto& pair : allocations_) {
        if (!pair.second.is_freed) {
            addresses.push_back(pair.first);
        }
    }

    if (addresses.empty()) return 0.0;

    std::sort(addresses.begin(), addresses.end());

    size_t total_gaps = 0;
    for (size_t i = 1; i < addresses.size(); ++i) {
        size_t gap = static_cast<size_t>(addresses[i]) - static_cast<size_t>(addresses[i-1]);
        total_gaps += gap;
    }

    double average_gap = static_cast<double>(total_gaps) / (addresses.size() - 1);
    return average_gap / 1024.0; // Normalize to KB
}

bool MemoryLeakDetector::detect_memory_leaks() const {
    std::lock_guard<std::mutex> lock(mutex_);

    size_t leaked_count = 0;
    for (const auto& pair : allocations_) {
        if (!pair.second.is_freed) {
            leaked_count++;
        }
    }

    return leaked_count > 0;
}

bool MemoryLeakDetector::detect_resource_leaks() const {
    std::lock_guard<std::mutex> lock(mutex_);

    size_t leaked_resources = 0;
    auto now = std::chrono::steady_clock::now();

    for (const auto& pair : resources_) {
        auto age = now - pair.second.creation_time;
        // Consider resources older than 5 minutes with no access as potential leaks
        if (age > std::chrono::minutes(5) &&
            (now - pair.second.last_access) > std::chrono::minutes(5)) {
            leaked_resources++;
        }
    }

    return leaked_resources > 0;
}

std::vector<std::string> MemoryLeakDetector::get_leak_warnings() const {
    std::vector<std::string> warnings;
    std::lock_guard<std::mutex> lock(mutex_);

    // Check for memory leaks
    size_t leaked_bytes = 0;
    for (const auto& pair : allocations_) {
        if (!pair.second.is_freed) {
            leaked_bytes += pair.second.size;
        }
    }

    if (leaked_bytes > 1024 * 1024) { // More than 1MB leaked
        warnings.push_back("Significant memory leak detected: " + format_memory_size(leaked_bytes));
    }

    // Check for resource leaks
    auto now = std::chrono::steady_clock::now();
    for (const auto& pair : resources_) {
        auto age = now - pair.second.creation_time;
        if (age > std::chrono::minutes(10)) {
            warnings.push_back("Long-lived resource: " + pair.second.name +
                               " (age: " + std::to_string(std::chrono::duration_cast<std::chrono::minutes>(age).count()) + "m)");
        }
    }

    // Check memory pressure
    size_t current_memory = get_process_memory_usage();
    if (current_memory > 1024) { // More than 1GB
        warnings.push_back("High memory usage: " + format_memory_size(current_memory * 1024 * 1024));
    }

    return warnings;
}

void MemoryLeakDetector::force_cleanup(const std::string& reason) {
    std::lock_guard<std::mutex> lock(mutex_);

    write_log("Force cleanup triggered: " + reason);

    // Clean up old resources
    cleanup_inactive_resources();

    // Perform leak detection
    perform_leak_detection();

    // Update statistics
    update_statistics();
}

bool MemoryLeakDetector::validate_memory_integrity() const {
    std::lock_guard<std::mutex> lock(mutex_);

    // Check for null pointers in allocation tracking
    for (const auto& pair : allocations_) {
        if (!pair.second.is_freed && pair.second.pointer == nullptr) {
            write_log("ERROR: Null pointer found in allocation tracking");
            return false;
        }
    }

    // Check for duplicate resource handles
    std::unordered_set<void*> unique_handles;
    for (const auto& pair : resources_) {
        if (unique_handles.find(pair.first) != unique_handles.end()) {
            write_log("ERROR: Duplicate resource handle found: " + std::to_string(reinterpret_cast<uintptr_t>(pair.first)));
            return false;
        }
        unique_handles.insert(pair.first);
    }

    return true;
}

void MemoryLeakDetector::reset_statistics() {
    std::lock_guard<std::mutex> lock(mutex_);

    stats_ = MemoryLeakStats();
    write_log("Memory statistics reset");
}

void MemoryLeakDetector::log_memory_operation(const std::string& operation, void* ptr, size_t size) {
    if (!enabled_) return;

    std::ostringstream msg;
    msg << operation << ": " << ptr << " (" << format_memory_size(size) << ")";
    write_log(msg.str());
}

void MemoryLeakDetector::dump_memory_state() const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::cout << "=== Memory State Dump ===\n";
    std::cout << "Active allocations: " << stats_.current_allocations << "\n";
    std::cout << "Total allocations: " << stats_.total_allocations << "\n";
    std::cout << "Total deallocations: " << stats_.total_deallocations << "\n";
    std::cout << "Process memory usage: " << get_process_memory_usage() << " MB\n";
    std::cout << "Available system memory: " << get_available_system_memory() << " MB\n";

    if (detect_memory_leaks()) {
        std::cout << "WARNING: Memory leaks detected!\n";
    }

    std::cout << "=======================\n";
}

void MemoryLeakDetector::enable_real_time_monitoring(bool enable) {
    if (enable) {
        // Start monitoring thread
        std::thread([this]() {
            while (enabled_) {
                std::this_thread::sleep_for(std::chrono::seconds(5));
                check_system_memory_pressure();
                cleanup_inactive_resources();
            }
        }).detach();

        write_log("Real-time memory monitoring enabled");
    }
}

// Private helper methods
void MemoryLeakDetector::update_statistics() {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - stats_.start_time).count();

    if (elapsed > 0) {
        stats_.allocation_rate = static_cast<double>(stats_.total_allocations) / elapsed;
        stats_.deallocation_rate = static_cast<double>(stats_.total_deallocations) / elapsed;
    }

    size_t current_memory = get_process_memory_usage();
    stats_.peak_memory_usage = std::max(stats_.peak_memory_usage, current_memory);
    stats_.last_update = now;

    // Calculate leaked bytes
    stats_.leaked_bytes = 0;
    for (const auto& pair : allocations_) {
        if (!pair.second.is_freed) {
            stats_.leaked_bytes += pair.second.size;
        }
    }
}

void MemoryLeakDetector::write_log(const std::string& message) {
    if (log_file_.is_open()) {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);

        log_file_ << "[" << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S") << "] "
                  << message << std::endl;
    }
}

std::string MemoryLeakDetector::resource_type_to_string(ResourceType type) const {
    switch (type) {
        case ResourceType::CPU_MEMORY: return "CPU_MEMORY";
        case ResourceType::GPU_MEMORY: return "GPU_MEMORY";
        case ResourceType::D3D11_RESOURCE: return "D3D11_RESOURCE";
        case ResourceType::IMGUI_CONTEXT: return "IMGUI_CONTEXT";
        case ResourceType::MESH_DATA: return "MESH_DATA";
        case ResourceType::GEOMETRY_POOL: return "GEOMETRY_POOL";
        case ResourceType::THREAD_POOL: return "THREAD_POOL";
        case ResourceType::FILE_HANDLE: return "FILE_HANDLE";
        case ResourceType::NETWORK_SOCKET: return "NETWORK_SOCKET";
        default: return "OTHER";
    }
}

std::string MemoryLeakDetector::format_memory_size(size_t bytes) const {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double size = static_cast<double>(bytes);
    int unit_index = 0;

    while (size >= 1024.0 && unit_index < 4) {
        size /= 1024.0;
        unit_index++;
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << size << " " << units[unit_index];
    return oss.str();
}

void MemoryLeakDetector::check_system_memory_pressure() {
    size_t available_memory = get_available_system_memory();
    size_t process_memory = get_process_memory_usage();

    if (available_memory < 500) { // Less than 500MB available
        std::ostringstream msg;
        msg << "WARNING: Low system memory (" << available_memory << "MB available, "
            << process_memory << "MB used by process)";
        write_log(msg.str());

        // Trigger cleanup
        cleanup_inactive_resources();
    }
}

void MemoryLeakDetector::cleanup_inactive_resources() {
    auto now = std::chrono::steady_clock::now();
    std::vector<void*> resources_to_cleanup;

    for (const auto& pair : resources_) {
        auto last_access = now - pair.second.last_access;
        // Clean up resources not accessed for more than 10 minutes
        if (last_access > std::chrono::minutes(10) &&
            pair.second.type != ResourceType::D3D11_RESOURCE) { // Don't auto-clean D3D11 resources
            resources_to_cleanup.push_back(pair.first);
        }
    }

    for (void* handle : resources_to_cleanup) {
        release_resource(handle, "auto_cleanup");
    }

    if (!resources_to_cleanup.empty()) {
        std::ostringstream msg;
        msg << "Auto-cleaned " << resources_to_cleanup.size() << " inactive resources";
        write_log(msg.str());
    }
}

void MemoryLeakDetector::perform_leak_detection() {
    if (detect_memory_leaks()) {
        write_log("Memory leak detection: Leaks detected");
        auto leaks = get_leaked_allocations();
        for (const auto& leak : leaks) {
            std::ostringstream msg;
            msg << "Leak: " << leak.pointer << " (" << format_memory_size(leak.size) << ") "
                << leak.type << " at " << leak.file << ":" << leak.line;
            write_log(msg.str());
        }
    }

    if (detect_resource_leaks()) {
        write_log("Resource leak detection: Potential leaks detected");
    }
}

size_t MemoryLeakDetector::get_working_set_size() const {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return pmc.WorkingSetSize / (1024 * 1024); // Convert to MB
    }
#else
    FILE* file = fopen("/proc/self/statm", "r");
    if (file) {
        unsigned long size, resident, share, text, lib, data, dt;
        fscanf(file, "%lu %lu %lu %lu %lu %lu %lu", &size, &resident, &share, &text, &lib, &data, &dt);
        fclose(file);
        return resident * (sysconf(_SC_PAGE_SIZE) / (1024 * 1024)); // Convert to MB
    }
#endif
    return 0;
}

size_t MemoryLeakDetector::get_private_bytes() const {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return pmc.PrivateUsage / (1024 * 1024); // Convert to MB
    }
#endif
    return 0;
}

size_t MemoryLeakDetector::get_virtual_memory_size() const {
#ifdef _WIN32
    MEMORYSTATUSEX memStatus;
    memStatus.dwLength = sizeof(MEMORYSTATUSEX);
    if (GlobalMemoryStatusEx(&memStatus)) {
        return memStatus.ullTotalVirtual / (1024 * 1024); // Convert to MB
    }
#endif
    return 0;
}

} // namespace memory
} // namespace turbo_snail