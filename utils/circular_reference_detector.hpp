/**
 * @file circular_reference_detector.hpp
 * @brief Detection and analysis of circular references in smart pointer usage
 *
 * This system helps identify and prevent circular references that can cause memory leaks.
 */

#pragma once

#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <vector>
#include <typeinfo>
#include <functional>
#include "memory_leak_detector.hpp"

namespace turbo_snail {
namespace memory {

/**
 * @brief Represents a relationship between smart pointers
 */
struct PointerRelationship {
    void* owner_ptr = nullptr;
    std::string owner_type;
    void* target_ptr = nullptr;
    std::string target_type;
    std::string relationship_type; // "shared", "weak", "unique"
    std::string context;
    bool is_potential_cycle = false;
    int ref_count = 0;

    PointerRelationship(void* owner, const std::string& owner_type,
                       void* target, const std::string& target_type,
                       const std::string& rel_type, const std::string& ctx)
        : owner_ptr(owner), owner_type(owner_type), target_ptr(target),
          target_type(target_type), relationship_type(rel_type), context(ctx) {}
};

/**
 * @brief Circular reference detection and analysis system
 */
class CircularReferenceDetector {
private:
    static CircularReferenceDetector* instance_;
    std::mutex mutex_;
    std::unordered_map<void*, std::vector<PointerRelationship>> relationships_;
    std::unordered_map<void*, std::string> pointer_types_;
    bool enabled_ = false;
    bool detailed_tracking_ = false;

    CircularReferenceDetector() = default;

public:
    static CircularReferenceDetector& instance() {
        static CircularReferenceDetector detector;
        return detector;
    }

    void enable(bool enable = true) {
        std::lock_guard<std::mutex> lock(mutex_);
        enabled_ = enable;
    }

    void set_detailed_tracking(bool detailed) {
        std::lock_guard<std::mutex> lock(mutex_);
        detailed_tracking_ = detailed;
    }

    /**
     * @brief Track a smart pointer relationship
     */
    void track_relationship(void* owner_ptr, const std::string& owner_type,
                          void* target_ptr, const std::string& target_type,
                          const std::string& relationship_type = "shared",
                          const std::string& context = "") {
        if (!enabled_) return;

        std::lock_guard<std::mutex> lock(mutex_);

        // Store the relationship
        relationships_[owner_ptr].emplace_back(
            owner_ptr, owner_type, target_ptr, target_type, relationship_type, context
        );

        // Store pointer type information
        pointer_types_[owner_ptr] = owner_type;
        pointer_types_[target_ptr] = target_type;

        // Check for potential cycles
        check_for_cycles(owner_ptr);
    }

    /**
     * @brief Stop tracking a pointer (typically called in destructors)
     */
    void remove_pointer(void* ptr, const std::string& context = "") {
        if (!enabled_) return;

        std::lock_guard<std::mutex> lock(mutex_);

        // Remove all relationships involving this pointer
        relationships_.erase(ptr);

        // Remove from relationships where this pointer is the target
        for (auto& [owner, rels] : relationships_) {
            rels.erase(
                std::remove_if(rels.begin(), rels.end(),
                    [ptr](const PointerRelationship& rel) {
                        return rel.target_ptr == ptr;
                    }),
                rels.end()
            );
        }

        // Remove from type mapping
        pointer_types_.erase(ptr);
    }

    /**
     * @brief Detect and report circular references
     */
    std::vector<std::vector<PointerRelationship>> detect_cycles() const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<std::vector<PointerRelationship>> cycles;
        std::unordered_set<void*> visited;

        for (const auto& [ptr, rels] : relationships_) {
            if (visited.find(ptr) == visited.end()) {
                std::vector<PointerRelationship> cycle;
                std::unordered_set<void*> path_visited;

                if (find_cycle(ptr, path_visited, cycle)) {
                    cycles.push_back(cycle);
                }

                visited.insert(path_visited.begin(), path_visited.end());
            }
        }

        return cycles;
    }

    /**
     * @brief Generate a detailed report of all relationships
     */
    std::string generate_relationship_report() const {
        std::lock_guard<std::mutex> lock(mutex_);

        std::ostringstream report;
        report << "=== Smart Pointer Relationship Analysis ===\n\n";

        report << "Total tracked pointers: " << pointer_types_.size() << "\n";
        report << "Total relationships: " <<
            std::accumulate(relationships_.begin(), relationships_.end(), 0,
                [](int sum, const auto& pair) { return sum + pair.second.size(); }) << "\n\n";

        // Group by pointer type
        std::unordered_map<std::string, int> type_counts;
        for (const auto& [ptr, type] : pointer_types_) {
            type_counts[type]++;
        }

        report << "Pointer Types:\n";
        for (const auto& [type, count] : type_counts) {
            report << "  " << type << ": " << count << " instances\n";
        }

        // Detect and report cycles
        auto cycles = detect_cycles();
        report << "\nDetected Circular References: " << cycles.size() << "\n";

        for (size_t i = 0; i < cycles.size(); ++i) {
            report << "\nCycle " << (i + 1) << ":\n";
            for (const auto& rel : cycles[i]) {
                report << "  " << rel.owner_type << " (" << rel.owner_ptr << ") -> "
                       << rel.target_type << " (" << rel.target_ptr << ")"
                       << " [" << rel.relationship_type << "] "
                       << "(" << rel.context << ")\n";
            }
        }

        // Report high-risk patterns
        report << "\nHigh-Risk Patterns:\n";
        for (const auto& [ptr, rels] : relationships_) {
            if (rels.size() > 5) {  // More than 5 relationships
                report << "  " << pointer_types_.at(ptr) << " has " << rels.size()
                       << " outgoing relationships (potential complexity issue)\n";
            }
        }

        return report.str();
    }

    /**
     * @brief Check if a specific pointer is part of a cycle
     */
    bool is_in_cycle(void* ptr) const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::unordered_set<void*> visited;
        std::vector<PointerRelationship> cycle;
        return find_cycle(ptr, visited, cycle);
    }

    /**
     * @brief Get all relationships for a specific pointer
     */
    std::vector<PointerRelationship> get_relationships(void* ptr) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = relationships_.find(ptr);
        return it != relationships_.end() ? it->second : std::vector<PointerRelationship>{};
    }

private:
    bool find_cycle(void* current_ptr, std::unordered_set<void*>& visited,
                   std::vector<PointerRelationship>& cycle_path) const {
        if (visited.find(current_ptr) != visited.end()) {
            // Found a cycle
            return true;
        }

        visited.insert(current_ptr);

        auto it = relationships_.find(current_ptr);
        if (it != relationships_.end()) {
            for (const auto& rel : it->second) {
                cycle_path.push_back(rel);
                if (find_cycle(rel.target_ptr, visited, cycle_path)) {
                    return true;
                }
                cycle_path.pop_back();
            }
        }

        visited.erase(current_ptr);
        return false;
    }
};

/**
 * @brief RAII wrapper for tracking shared_ptr relationships
 */
template<typename T>
class TrackedSharedPtr {
public:
    template<typename... Args>
    explicit TrackedSharedPtr(const std::string& context, Args&&... args)
        : ptr_(std::make_shared<T>(std::forward<Args>(args)...)), context_(context) {
        track_creation();
    }

    explicit TrackedSharedPtr(std::shared_ptr<T> ptr, const std::string& context)
        : ptr_(ptr), context_(context) {
        track_creation();
    }

    ~TrackedSharedPtr() {
        track_destruction();
    }

    // Pointer interface
    T* get() const { return ptr_.get(); }
    T& operator*() const { return *ptr_; }
    T* operator->() const { return ptr_.get(); }
    const std::shared_ptr<T>& get_shared() const { return ptr_; }

    // Bool conversion
    explicit operator bool() const { return ptr_ != nullptr; }

    // Reset functionality
    void reset() {
        track_destruction();
        ptr_.reset();
    }

    template<typename U>
    void reset(U* ptr) {
        track_destruction();
        ptr_.reset(ptr);
        if (ptr) {
            track_creation();
        }
    }

    // Relationship tracking
    void track_relationship_to(std::shared_ptr<void> target, const std::string& target_type,
                              const std::string& relationship_type = "shared") {
        if (ptr_ && target) {
            CircularReferenceDetector::instance().track_relationship(
                static_cast<void*>(ptr_.get()), typeid(T).name(),
                static_cast<void*>(target.get()), target_type,
                relationship_type, context_
            );
        }
    }

private:
    std::shared_ptr<T> ptr_;
    std::string context_;

    void track_creation() {
        if (ptr_) {
            MemoryLeakDetector::instance().track_allocation(
                static_cast<void*>(ptr_.get()), sizeof(T),
                __FILE__, __LINE__, __FUNCTION__, "TrackedSharedPtr"
            );
        }
    }

    void track_destruction() {
        if (ptr_) {
            MemoryLeakDetector::instance().track_deallocation(
                static_cast<void*>(ptr_.get()), __FILE__, __LINE__, __FUNCTION__
            );
            CircularReferenceDetector::instance().remove_pointer(
                static_cast<void*>(ptr_.get()), context_
            );
        }
    }
};

/**
 * @brief Convenience macro for creating tracked shared pointers
 */
#define MAKE_TRACKED_SHARED(Type, context, ...) \
    TrackedSharedPtr<Type>(context, __VA_ARGS__)

/**
 * @brief Macro for tracking relationships between shared pointers
 */
#define TRACK_SHARED_RELATIONSHIP(owner_ptr, target_ptr, target_type, relationship_type) \
    do { \
        if (owner_ptr && target_ptr) { \
            CircularReferenceDetector::instance().track_relationship( \
                static_cast<void*>(owner_ptr.get()), typeid(*owner_ptr).name(), \
                static_cast<void*>(target_ptr.get()), target_type, \
                relationship_type, __FUNCTION__ \
            ); \
        } \
    } while(0)

} // namespace memory
} // namespace turbo_snail