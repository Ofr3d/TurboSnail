/**
 * @file slicing_arena_allocator.hpp
 * @brief High-performance arena allocator for temporary slicing operations
 *
 * This file provides a specialized arena allocator designed for the temporary
 * memory requirements of 3D slicing operations, with support for nested scopes
 * and efficient cleanup.
 */

#pragma once

#include "advanced_memory_allocator.hpp"
#include <vector>
#include <stack>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>

namespace turbo_snail {
namespace memory {

// Constants for slicing arena allocator
constexpr size_t SLICING_ARENA_DEFAULT_SIZE = 64 * 1024 * 1024; // 64MB default
constexpr size_t SLICING_ARENA_MIN_SIZE = 1 * 1024 * 1024;    // 1MB minimum
constexpr size_t SLICING_ARENA_MAX_SIZE = 512 * 1024 * 1024;  // 512MB maximum
constexpr size_t MAX_NESTED_SCOPES = 32;

/**
 * @brief Memory block for arena allocation
 */
struct ArenaBlock {
    void* memory;
    size_t size;
    size_t used;
    ArenaBlock* next;

    ArenaBlock(void* mem, size_t sz) : memory(mem), size(sz), used(0), next(nullptr) {}
};

/**
 * @brief Scoped memory arena for temporary allocations
 */
class ScopedArena {
public:
    explicit ScopedArena(size_t initial_size = SLICING_ARENA_DEFAULT_SIZE);
    ~ScopedArena();

    // Non-copyable
    ScopedArena(const ScopedArena&) = delete;
    ScopedArena& operator=(const ScopedArena&) = delete;

    // Moveable
    ScopedArena(ScopedArena&& other) noexcept;
    ScopedArena& operator=(ScopedArena&& other) noexcept;

    /**
     * @brief Allocate memory from arena
     */
    void* allocate(size_t size, size_t alignment = SIMD_ALIGNMENT);

    /**
     * @brief Allocate aligned object from arena
     */
    template<typename T, typename... Args>
    T* allocate_object(Args&&... args) {
        void* memory = allocate(sizeof(T), alignof(T));
        return new (memory) T(std::forward<Args>(args)...);
    }

    /**
     * @brief Allocate array from arena
     */
    template<typename T>
    T* allocate_array(size_t count) {
        void* memory = allocate(count * sizeof(T), alignof(T));
        return static_cast<T*>(memory);
    }

    /**
     * @brief Reset arena to beginning (reclaim all memory)
     */
    void reset();

    /**
     * @brief Push a new memory scope
     */
    void push_scope();

    /**
     * @brief Pop to previous memory scope
     */
    void pop_scope();

    /**
     * @brief Get current scope depth
     */
    size_t get_scope_depth() const { return scope_stack_.size(); }

    /**
     * @brief Get arena statistics
     */
    struct ArenaStats {
        size_t total_blocks;
        size_t current_block_size;
        size_t used_bytes;
        size_t total_capacity;
        size_t scope_depth;
        double fragmentation_ratio;
        size_t peak_usage;
    };

    ArenaStats get_stats() const;

    /**
     * @brief Enable/disable memory tracking
     */
    void enable_tracking(bool enable) { tracking_enabled_ = enable; }

private:
    struct ScopeMarker {
        ArenaBlock* block;
        size_t position;
        size_t scope_id;
    };

    void allocate_new_block(size_t min_size);
    void cleanup_blocks();

    std::vector<ArenaBlock*> blocks_;
    ArenaBlock* current_block_;
    std::stack<ScopeMarker> scope_stack_;
    size_t next_scope_id_;
    size_t total_capacity_;
    size_t peak_usage_;
    bool tracking_enabled_;

    // Thread safety for multi-threaded arenas
    std::mutex mutex_;
};

/**
 * @brief Thread-local slicing arena allocator
 */
class ThreadLocalSlicingArena {
public:
    /**
     * @brief Get thread-local arena instance
     */
    static ThreadLocalSlicingArena& instance();

    /**
     * @brief Get or create arena for current thread
     */
    ScopedArena& get_arena(size_t size = SLICING_ARENA_DEFAULT_SIZE);

    /**
     * @brief Reset current thread's arena
     */
    void reset_arena();

    /**
     * @brief Get statistics for current thread's arena
     */
    ScopedArena::ArenaStats get_stats() const;

    /**
     * @brief Set default arena size for new threads
     */
    void set_default_size(size_t size) { default_size_ = size; }

private:
    ThreadLocalSlicingArena(size_t default_size = SLICING_ARENA_DEFAULT_SIZE);
    ~ThreadLocalSlicingArena();

    thread_local static ScopedArena* thread_arena_;
    thread_local static bool arena_initialized_;
    size_t default_size_;
};

/**
 * @brief Slicing-specific arena allocator with type safety
 */
class SlicingArena {
public:
    /**
     * @brief Create a slicing arena with optimal size for slicing operations
     */
    explicit SlicingArena(size_t estimated_triangles = 50000, size_t estimated_layers = 1000);

    /**
     * @brief Allocate slicing-specific data structures
     */

    // Layer data structures
    struct LayerData {
        double z_height;
        std::vector<geometry::Point2D> contour_points;
        std::vector<geometry::LineSegment2D> segments;
        std::vector<std::vector<geometry::Point2D>> polygons;
        size_t triangle_count;
        double processing_time_ms;
        bool is_cached;
    };

    // Allocate layer data
    LayerData* allocate_layer_data(size_t estimated_points = 1000,
                                  size_t estimated_segments = 500,
                                  size_t estimated_polygons = 50);

    // Triangle intersection data
    struct IntersectionData {
        geometry::Point2D intersection_point;
        geometry::LineSegment2D segment;
        double t_parameter;
        size_t triangle_index;
    };

    IntersectionData* allocate_intersection_data();
    IntersectionData* allocate_intersection_array(size_t count);

    // Perimeter generation data
    struct PerimeterData {
        std::vector<geometry::Point2D> points;
        std::vector<double> widths;
        std::vector<double> speeds;
        bool is_external;
        size_t layer_index;
    };

    PerimeterData* allocate_perimeter_data(size_t estimated_points = 1000);

    // Infill pattern data
    struct InfillData {
        std::vector<geometry::LineSegment2D> lines;
        std::vector<double> densities;
        double spacing;
        double angle;
        std::string pattern_type;
    };

    InfillData* allocate_infill_data(size_t estimated_lines = 10000);

    // Support structure data
    struct SupportData {
        std::vector<geometry::LineSegment2D> support_lines;
        std::vector<double> support_heights;
        double density;
        double angle;
        size_t layer_start;
        size_t layer_end;
    };

    SupportData* allocate_support_data(size_t estimated_lines = 5000);

    // G-code generation data
    struct GCodeData {
        std::vector<std::string> commands;
        std::vector<double> positions_x;
        std::vector<double> positions_y;
        std::vector<double> positions_z;
        std::vector<double> extrusions;
        std::vector<double> speeds;
    };

    GCodeData* allocate_gcode_data(size_t estimated_commands = 50000);

    /**
     * @brief Specialized allocation for slicing operations
     */

    // Allocate arrays of geometric primitives
    geometry::Point2D* allocate_point2d_array(size_t count);
    geometry::LineSegment2D* allocate_line_segment_array(size_t count);
    geometry::Triangle* allocate_triangle_array(size_t count);

    // Allocate temporary buffers for intersection calculations
    void* allocate_intersection_buffer(size_t size);

    /**
     * @brief Memory management
     */
    void reset();
    ScopedArena::ArenaStats get_stats() const;

    /**
     * @brief Scoped allocation helpers
     */
    template<typename T>
    class ScopedAllocation {
    public:
        ScopedAllocation(SlicingArena& arena, T* ptr) : arena_(arena), ptr_(ptr) {}
        ~ScopedAllocation() { arena_.deallocate(ptr_); }

        T& operator*() { return *ptr_; }
        T* operator->() { return ptr_; }
        T* get() { return ptr_; }

    private:
        SlicingArena& arena_;
        T* ptr_;
    };

    template<typename T>
    ScopedAllocation<T> make_scoped(T* ptr) {
        return ScopedAllocation<T>(*this, ptr);
    }

private:
    void deallocate(void* ptr);

    ScopedArena arena_;
    std::unordered_map<void*, size_t> allocations_; // Track allocations for cleanup
    mutable std::mutex mutex_;
};

/**
 * @brief RAII helper for arena scopes
 */
class ArenaScope {
public:
    explicit ArenaScope(ScopedArena& arena) : arena_(arena) {
        arena_.push_scope();
    }

    ~ArenaScope() {
        arena_.pop_scope();
    }

    // Non-copyable
    ArenaScope(const ArenaScope&) = delete;
    ArenaScope& operator=(const ArenaScope&) = delete;

private:
    ScopedArena& arena_;
};

/**
 * @brief STL allocator compatible with slicing arenas
 */
template<typename T>
class SlicingArenaAllocator {
public:
    using value_type = T;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;

    template<typename U>
    struct rebind {
        using other = SlicingArenaAllocator<U>;
    };

    SlicingArenaAllocator(SlicingArena& arena) : arena_(&arena) {}
    SlicingArenaAllocator(const SlicingArenaAllocator& other) : arena_(other.arena_) {}

    template<typename U>
    SlicingArenaAllocator(const SlicingArenaAllocator<U>& other) : arena_(other.arena_) {}

    pointer allocate(size_type n) {
        if (n == 0) return nullptr;
        return arena_->allocate_array<T>(n);
    }

    void deallocate(pointer p, size_type n) {
        // Arena allocation doesn't require explicit deallocation
        // Memory is reclaimed when arena is reset
    }

    template<typename U, typename... Args>
    void construct(U* p, Args&&... args) {
        new (p) U(std::forward<Args>(args)...);
    }

    template<typename U>
    void destroy(U* p) {
        p->~U();
    }

    // Get the associated arena
    SlicingArena& get_arena() const { return *arena_; }

private:
    SlicingArena* arena_;

    template<typename U>
    friend class SlicingArenaAllocator;
};

template<typename T, typename U>
bool operator==(const SlicingArenaAllocator<T>& a, const SlicingArenaAllocator<U>& b) {
    return &a.get_arena() == &b.get_arena();
}

template<typename T, typename U>
bool operator!=(const SlicingArenaAllocator<T>& a, const SlicingArenaAllocator<U>& b) {
    return !(a == b);
}

/**
 * @brief Type aliases for slicing arena containers
 */
template<typename T>
using SlicingArenaVector = std::vector<T, SlicingArenaAllocator<T>>;

using SlicingPointVector = SlicingArenaVector<geometry::Point2D>;
using SlicingSegmentVector = SlicingArenaVector<geometry::LineSegment2D>;
using SlicingTriangleVector = SlicingArenaVector<geometry::Triangle>;
using SlicingPolygonVector = SlicingArenaVector<std::vector<geometry::Point2D>>;

/**
 * @brief Convenience macros for arena allocation
 */
#define ARENA_NEW(Type, arena, ...) \
    arena.allocate_object<Type>(__VA_ARGS__)

#define ARENA_ARRAY(Type, arena, count) \
    arena.allocate_array<Type>(count)

#define ARENA_SCOPE(arena) \
    turbo_snail::memory::ArenaScope arena_scope(arena)

#define SLICING_ARENA_NEW(Type, ...) \
    turbo_snail::memory::ThreadLocalSlicingArena::instance().get_arena().allocate_object<Type>(__VA_ARGS__)

#define SLICING_ARENA_ARRAY(Type, count) \
    turbo_snail::memory::ThreadLocalSlicingArena::instance().get_arena().allocate_array<Type>(count)

#define SLICING_ARENA_SCOPE() \
    turbo_snail::memory::ArenaScope scope(turbo_snail::memory::ThreadLocalSlicingArena::instance().get_arena())

} // namespace memory
} // namespace turbo_snail