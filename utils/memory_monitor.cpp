#include "memory_monitor.hpp"
#include "logging.hpp"
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#pragma comment(lib, "psapi.lib")
#else
#include <unistd.h>
#include <fstream>
#include <string>
#endif

namespace turbo_snail {
namespace utils {

void MemoryMonitor::update_memory_usage() {
    // Throttle updates to once per second
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - stats_.last_check);
    
    if (elapsed.count() < 1 && stats_.current_usage_mb > 0) {
        return; // Skip update if less than 1 second has passed
    }
    
    if (updating_.exchange(true)) {
        return; // Already updating in another thread
    }
    
    stats_.last_check = now;
    
#ifdef _WIN32
    // Windows implementation using Windows API
    PROCESS_MEMORY_COUNTERS_EX pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
        stats_.current_usage_mb = pmc.WorkingSetSize / (1024 * 1024);
        stats_.peak_usage_mb = (std::max)(stats_.peak_usage_mb, stats_.current_usage_mb);
    }
#else
    // Linux implementation using /proc/self/status
    std::ifstream status_file("/proc/self/status");
    std::string line;
    
    while (std::getline(status_file, line)) {
        if (line.substr(0, 6) == "VmRSS:") {
            // Extract memory usage in kB and convert to MB
            size_t pos = line.find_last_of('\t');
            if (pos != std::string::npos) {
                size_t kb = std::stoull(line.substr(pos + 1));
                stats_.current_usage_mb = kb / 1024;
                stats_.peak_usage_mb = (std::max)(stats_.peak_usage_mb, stats_.current_usage_mb);
            }
            break;
        }
    }
#endif
    
    // Check if limit exceeded
    if (stats_.current_usage_mb > stats_.limit_mb) {
        stats_.limit_exceeded = true;
        Logger::instance().warn("⚠️ Memory usage (" + std::to_string(stats_.current_usage_mb) + 
                               "MB) exceeds limit (" + std::to_string(stats_.limit_mb) + "MB)");
    }
    
    updating_.store(false);
}

} // namespace utils
} // namespace turbo_snail