/**
 * @file slicing_arena_allocator.cpp
 * @brief Implementation of high-performance arena allocator for slicing operations
 */

#include "slicing_arena_allocator.hpp"
#include "logging.hpp"
#include <algorithm>

namespace turbo_snail {
namespace memory {

// ScopedArena implementation
ScopedArena::ScopedArena(size_t initial_size)
    : current_block_(nullptr), next_scope_id_(0), total_capacity_(0), peak_usage_(0), tracking_enabled_(false) {
    allocate_new_block(std::max(initial_size, SLICING_ARENA_MIN_SIZE));
}

ScopedArena::~ScopedArena() {
    cleanup_blocks();
}

ScopedArena::ScopedArena(ScopedArena&& other) noexcept
    : blocks_(std::move(other.blocks_)),
      current_block_(other.current_block_),
      scope_stack_(std::move(other.scope_stack_)),
      next_scope_id_(other.next_scope_id_),
      total_capacity_(other.total_capacity_),
      peak_usage_(other.peak_usage_),
      tracking_enabled_(other.tracking_enabled_) {
    other.blocks_.clear();
    other.current_block_ = nullptr;
    other.scope_stack_ = std::stack<ScopeMarker>();
    other.total_capacity_ = 0;
    other.peak_usage_ = 0;
}

ScopedArena& ScopedArena::operator=(ScopedArena&& other) noexcept {
    if (this != &other) {
        cleanup_blocks();

        blocks_ = std::move(other.blocks_);
        current_block_ = other.current_block_;
        scope_stack_ = std::move(other.scope_stack_);
        next_scope_id_ = other.next_scope_id_;
        total_capacity_ = other.total_capacity_;
        peak_usage_ = other.peak_usage_;
        tracking_enabled_ = other.tracking_enabled_;

        other.blocks_.clear();
        other.current_block_ = nullptr;
        other.scope_stack_ = std::stack<ScopeMarker>();
        other.total_capacity_ = 0;
        other.peak_usage_ = 0;
    }
    return *this;
}

void* ScopedArena::allocate(size_t size, size_t alignment) {
    std::lock_guard<std::mutex> lock(mutex_);

    size_t aligned_pos = AlignmentUtils::align_size(current_block_->used, alignment);

    if (aligned_pos + size > current_block_->size) {
        allocate_new_block(std::max(size * 2, current_block_->size));
        aligned_pos = 0;
    }

    void* ptr = static_cast<char*>(current_block_->memory) + aligned_pos;
    current_block_->used = aligned_pos + size;

    // Update peak usage
    size_t total_used = 0;
    for (const auto* block : blocks_) {
        total_used += block->used;
    }

    if (total_used > peak_usage_) {
        peak_usage_ = total_used;
    }

    // Track allocation if enabled
    if (tracking_enabled_) {
        MemoryTracker::instance().track_allocation(ptr, size, "slicing_arena");
    }

    return ptr;
}

void ScopedArena::reset() {
    std::lock_guard<std::mutex> lock(mutex_);

    // Reset all blocks to unused state
    for (auto* block : blocks_) {
        block->used = 0;
    }

    // Set current block to first block
    current_block_ = blocks_.empty() ? nullptr : blocks_[0];

    // Clear scope stack
    while (!scope_stack_.empty()) {
        scope_stack_.pop();
    }

    next_scope_id_ = 0;
}

void ScopedArena::push_scope() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (scope_stack_.size() >= MAX_NESTED_SCOPES) {
        Logger::instance().warn("Maximum nested scope depth reached in arena");
        return;
    }

    scope_stack_.push({
        current_block_,
        current_block_->used,
        next_scope_id_++
    });
}

void ScopedArena::pop_scope() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (scope_stack_.empty()) {
        Logger::instance().warn("Attempted to pop from empty scope stack");
        return;
    }

    ScopeMarker marker = scope_stack_.top();
    scope_stack_.pop();

    // Reset to previous scope
    current_block_ = marker.block;
    current_block_->used = marker.position;

    // Reclaim any blocks allocated after this scope
    auto it = std::find(blocks_.begin(), blocks_.end(), marker.block);
    if (it != blocks_.end()) {
        ++it; // Start from next block
        while (it != blocks_.end()) {
            ArenaBlock* block = *it;
            _aligned_free(block->memory);
            delete block;
            it = blocks_.erase(it);
        }
    }
}

ScopedArena::ArenaStats ScopedArena::get_stats() const {
    std::lock_guard<std::mutex> lock(mutex_);

    size_t total_used = 0;
    for (const auto* block : blocks_) {
        total_used += block->used;
    }

    double fragmentation_ratio = 0.0;
    if (total_capacity_ > 0 && total_used > 0) {
        fragmentation_ratio = 1.0 - (static_cast<double>(total_used) / total_capacity_);
    }

    return ArenaStats{
        blocks_.size(),
        current_block_ ? current_block_->size : 0,
        total_used,
        total_capacity_,
        scope_stack_.size(),
        fragmentation_ratio,
        peak_usage_
    };
}

void ScopedArena::allocate_new_block(size_t min_size) {
    size_t block_size = AlignmentUtils::next_power_of_two(min_size);
    block_size = std::min(block_size, SLICING_ARENA_MAX_SIZE);

    void* memory = _aligned_malloc(block_size, SIMD_ALIGNMENT);
    if (!memory) {
        throw std::bad_alloc();
    }

    ArenaBlock* block = new ArenaBlock(memory, block_size);
    blocks_.push_back(block);
    current_block_ = block;
    total_capacity_ += block_size;

    if (tracking_enabled_) {
        MemoryTracker::instance().track_allocation(memory, block_size, "slicing_arena_block");
    }
}

void ScopedArena::cleanup_blocks() {
    for (auto* block : blocks_) {
        if (tracking_enabled_) {
            MemoryTracker::instance().track_deallocation(block->memory, block->size);
        }
        _aligned_free(block->memory);
        delete block;
    }
    blocks_.clear();
    current_block_ = nullptr;
}

// ThreadLocalSlicingArena implementation
thread_local ScopedArena* ThreadLocalSlicingArena::thread_arena_ = nullptr;
thread_local bool ThreadLocalSlicingArena::arena_initialized_ = false;

ThreadLocalSlicingArena::ThreadLocalSlicingArena(size_t default_size)
    : default_size_(default_size) {
}

ThreadLocalSlicingArena::~ThreadLocalSlicingArena() {
    // Cleanup is handled by individual thread arenas
}

ThreadLocalSlicingArena& ThreadLocalSlicingArena::instance() {
    static ThreadLocalSlicingArena instance;
    return instance;
}

ScopedArena& ThreadLocalSlicingArena::get_arena(size_t size) {
    if (!arena_initialized_ || !thread_arena_) {
        size_t arena_size = size > 0 ? size : default_size_;
        thread_arena_ = new ScopedArena(arena_size);
        arena_initialized_ = true;
    }
    return *thread_arena_;
}

void ThreadLocalSlicingArena::reset_arena() {
    if (thread_arena_) {
        thread_arena_->reset();
    }
}

ScopedArena::ArenaStats ThreadLocalSlicingArena::get_stats() const {
    if (thread_arena_) {
        return thread_arena_->get_stats();
    }
    return ScopedArena::ArenaStats{};
}

// SlicingArena implementation
SlicingArena::SlicingArena(size_t estimated_triangles, size_t estimated_layers) {
    // Estimate arena size based on workload
    size_t estimated_size = estimated_triangles * 100 +  // Triangle processing
                          estimated_layers * 10000 +   // Layer data
                          16 * 1024 * 1024;            // Base overhead (16MB)

    estimated_size = std::min(estimated_size, SLICING_ARENA_MAX_SIZE);
    estimated_size = std::max(estimated_size, SLICING_ARENA_MIN_SIZE);

    arena_ = ScopedArena(estimated_size);
}

SlicingArena::LayerData* SlicingArena::allocate_layer_data(size_t estimated_points,
                                                          size_t estimated_segments,
                                                          size_t estimated_polygons) {
    std::lock_guard<std::mutex> lock(mutex_);

    LayerData* layer_data = arena_.allocate_object<LayerData>();
    allocations_[layer_data] = sizeof(LayerData);

    // Pre-allocate vectors for better performance
    if (estimated_points > 0) {
        layer_data->contour_points = SlicingPointVector(arena_);
        layer_data->contour_points.reserve(estimated_points);
    }

    if (estimated_segments > 0) {
        layer_data->segments = SlicingSegmentVector(arena_);
        layer_data->segments.reserve(estimated_segments);
    }

    if (estimated_polygons > 0) {
        layer_data->polygons = SlicingPolygonVector(arena_);
        layer_data->polygons.reserve(estimated_polygons);
    }

    return layer_data;
}

SlicingArena::IntersectionData* SlicingArena::allocate_intersection_data() {
    std::lock_guard<std::mutex> lock(mutex_);
    IntersectionData* data = arena_.allocate_object<IntersectionData>();
    allocations_[data] = sizeof(IntersectionData);
    return data;
}

SlicingArena::IntersectionData* SlicingArena::allocate_intersection_array(size_t count) {
    std::lock_guard<std::mutex> lock(mutex_);
    IntersectionData* data = arena_.allocate_array<IntersectionData>(count);
    allocations_[data] = count * sizeof(IntersectionData);
    return data;
}

SlicingArena::PerimeterData* SlicingArena::allocate_perimeter_data(size_t estimated_points) {
    std::lock_guard<std::mutex> lock(mutex_);

    PerimeterData* data = arena_.allocate_object<PerimeterData>();
    allocations_[data] = sizeof(PerimeterData);

    if (estimated_points > 0) {
        data->points = SlicingPointVector(arena_);
        data->points.reserve(estimated_points);
        data->widths = SlicingArenaVector<double>(arena_);
        data->widths.reserve(estimated_points);
        data->speeds = SlicingArenaVector<double>(arena_);
        data->speeds.reserve(estimated_points);
    }

    return data;
}

SlicingArena::InfillData* SlicingArena::allocate_infill_data(size_t estimated_lines) {
    std::lock_guard<std::mutex> lock(mutex_);

    InfillData* data = arena_.allocate_object<InfillData>();
    allocations_[data] = sizeof(InfillData);

    if (estimated_lines > 0) {
        data->lines = SlicingSegmentVector(arena_);
        data->lines.reserve(estimated_lines);
        data->densities = SlicingArenaVector<double>(arena_);
        data->densities.reserve(estimated_lines);
    }

    return data;
}

SlicingArena::SupportData* SlicingArena::allocate_support_data(size_t estimated_lines) {
    std::lock_guard<std::mutex> lock(mutex_);

    SupportData* data = arena_.allocate_object<SupportData>();
    allocations_[data] = sizeof(SupportData);

    if (estimated_lines > 0) {
        data->support_lines = SlicingSegmentVector(arena_);
        data->support_lines.reserve(estimated_lines);
        data->support_heights = SlicingArenaVector<double>(arena_);
        data->support_heights.reserve(estimated_lines);
    }

    return data;
}

SlicingArena::GCodeData* SlicingArena::allocate_gcode_data(size_t estimated_commands) {
    std::lock_guard<std::mutex> lock(mutex_);

    GCodeData* data = arena_.allocate_object<GCodeData>();
    allocations_[data] = sizeof(GCodeData);

    if (estimated_commands > 0) {
        data->commands = SlicingArenaVector<std::string>(arena_);
        data->commands.reserve(estimated_commands);
        data->positions_x = SlicingArenaVector<double>(arena_);
        data->positions_x.reserve(estimated_commands);
        data->positions_y = SlicingArenaVector<double>(arena_);
        data->positions_y.reserve(estimated_commands);
        data->positions_z = SlicingArenaVector<double>(arena_);
        data->positions_z.reserve(estimated_commands);
        data->extrusions = SlicingArenaVector<double>(arena_);
        data->extrusions.reserve(estimated_commands);
        data->speeds = SlicingArenaVector<double>(arena_);
        data->speeds.reserve(estimated_commands);
    }

    return data;
}

geometry::Point2D* SlicingArena::allocate_point2d_array(size_t count) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto* array = arena_.allocate_array<geometry::Point2D>(count);
    allocations_[array] = count * sizeof(geometry::Point2D);
    return array;
}

geometry::LineSegment2D* SlicingArena::allocate_line_segment_array(size_t count) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto* array = arena_.allocate_array<geometry::LineSegment2D>(count);
    allocations_[array] = count * sizeof(geometry::LineSegment2D);
    return array;
}

geometry::Triangle* SlicingArena::allocate_triangle_array(size_t count) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto* array = arena_.allocate_array<geometry::Triangle>(count);
    allocations_[array] = count * sizeof(geometry::Triangle);
    return array;
}

void* SlicingArena::allocate_intersection_buffer(size_t size) {
    std::lock_guard<std::mutex> lock(mutex_);
    void* buffer = arena_.allocate(size, SIMD_ALIGNMENT);
    allocations_[buffer] = size;
    return buffer;
}

void SlicingArena::deallocate(void* ptr) {
    // Arena allocation doesn't require explicit deallocation
    // This method is provided for completeness and tracking
    std::lock_guard<std::mutex> lock(mutex_);
    allocations_.erase(ptr);
}

void SlicingArena::reset() {
    std::lock_guard<std::mutex> lock(mutex_);
    arena_.reset();
    allocations_.clear();
}

ScopedArena::ArenaStats SlicingArena::get_stats() const {
    return arena_.get_stats();
}

} // namespace memory
} // namespace turbo_snail