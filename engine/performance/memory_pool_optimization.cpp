/**
 * @file memory_pool_optimization.cpp
 * @brief Implementation of Memory Pool Optimization
 */

#include "memory_pool_optimization.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <numeric>
#include <sstream>

namespace turbo_snail {
namespace memory {

// IntersectionMemoryPool implementation

IntersectionMemoryPool::IntersectionMemoryPool(size_t initial_capacity)
    : initial_capacity_(initial_capacity), block_size_(initial_capacity),
      pool_size_(0), total_allocations_(0), total_deallocations_(0), cache_hits_(0) {

    // Pre-allocate initial capacity
    allocate_block(initial_capacity_);
}

IntersectionMemoryPool::~IntersectionMemoryPool() {
    clear();
}

geometry::TrianglePlaneIntersection* IntersectionMemoryPool::allocate() {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    total_allocations_++;

    if (!free_objects_.empty()) {
        // Reuse object from pool
        auto* obj = free_objects_.back();
        free_objects_.pop_back();
        cache_hits_++;
        return obj;
    }

    // Allocate new block if needed
    if (free_objects_.empty()) {
        allocate_block(block_size_);
    }

    if (!free_objects_.empty()) {
        auto* obj = free_objects_.back();
        free_objects_.pop_back();
        return obj;
    }

    // Fallback to direct allocation
    return new geometry::TrianglePlaneIntersection();
}

void IntersectionMemoryPool::deallocate(geometry::TrianglePlaneIntersection* obj) {
    if (!obj) return;

    std::lock_guard<std::mutex> lock(pool_mutex_);

    total_deallocations_++;

    // Reset object state
    *obj = geometry::TrianglePlaneIntersection();

    // Add back to free list
    free_objects_.push_back(obj);
}

std::vector<geometry::TrianglePlaneIntersection*> IntersectionMemoryPool::allocate_array(size_t size) {
    std::vector<geometry::TrianglePlaneIntersection*> result;
    result.reserve(size);

    std::lock_guard<std::mutex> lock(pool_mutex_);

    total_allocations_ += size;

    // Try to allocate from pool first
    for (size_t i = 0; i < size && !free_objects_.empty(); ++i) {
        auto* obj = free_objects_.back();
        free_objects_.pop_back();
        cache_hits_++;
        result.push_back(obj);
    }

    // Allocate remaining objects
    size_t remaining = size - result.size();
    if (remaining > 0) {
        // Allocate new block if needed
        if (remaining > block_size_) {
            allocate_block(remaining);
        } else if (free_objects_.empty()) {
            allocate_block(block_size_);
        }

        for (size_t i = 0; i < remaining && !free_objects_.empty(); ++i) {
            auto* obj = free_objects_.back();
            free_objects_.pop_back();
            result.push_back(obj);
        }

        // Fallback for any remaining objects
        while (result.size() < size) {
            result.push_back(new geometry::TrianglePlaneIntersection());
        }
    }

    return result;
}

void IntersectionMemoryPool::deallocate_array(const std::vector<geometry::TrianglePlaneIntersection*>& objects) {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    total_deallocations_ += objects.size();

    for (auto* obj : objects) {
        if (obj) {
            *obj = geometry::TrianglePlaneIntersection();
            free_objects_.push_back(obj);
        }
    }
}

void IntersectionMemoryPool::clear() {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    // Free all blocks
    object_blocks_.clear();
    free_objects_.clear();
    pool_size_ = 0;

    utils::Logger::instance().info("🧹 Intersection memory pool cleared");
}

std::string IntersectionMemoryPool::get_statistics() const {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    std::ostringstream oss;

    oss << "Intersection Memory Pool Statistics:\n";
    oss << "  Pool size: " << pool_size_ << "\n";
    oss << "  Free objects: " << free_objects_.size() << "\n";
    oss << "  Total allocations: " << total_allocations_ << "\n";
    oss << "  Total deallocations: " << total_deallocations_ << "\n";
    oss << "  Cache hits: " << cache_hits_ << "\n";

    if (total_allocations_ > 0) {
        double hit_rate = 100.0 * cache_hits_ / total_allocations_;
        oss << "  Cache hit rate: " << hit_rate << "%\n";
    }

    oss << "  Block size: " << block_size_ << "\n";
    oss << "  Memory blocks: " << object_blocks_.size() << "\n";
    oss << "  Memory usage: " << get_memory_usage_mb() << "MB\n";

    return oss.str();
}

double IntersectionMemoryPool::get_memory_usage_mb() const {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    size_t total_memory = 0;

    // Calculate memory from blocks
    for (const auto& block : object_blocks_) {
        total_memory += sizeof(geometry::TrianglePlaneIntersection) * block_size_;
    }

    // Calculate memory from free list
    total_memory += sizeof(geometry::TrianglePlaneIntersection*) * free_objects_.capacity();

    return total_memory / (1024.0 * 1024.0);
}

void IntersectionMemoryPool::allocate_block(size_t block_size) {
    try {
        auto block = std::make_unique<geometry::TrianglePlaneIntersection[]>(block_size);
        object_blocks_.push_back(std::move(block));

        // Add objects to free list
        auto* block_ptr = object_blocks_.back().get();
        for (size_t i = 0; i < block_size; ++i) {
            free_objects_.push_back(&block_ptr[i]);
        }

        pool_size_ += block_size;
        utils::Logger::instance().debug("📦 Allocated memory block: " +
                                         std::to_string(block_size) + " objects");
    } catch (const std::bad_alloc& e) {
        utils::Logger::instance().error("💥 Failed to allocate memory block: " + std::string(e.what()));
    }
}

size_t IntersectionMemoryPool::get_optimal_block_size() const {
    // Simple heuristic: double the current block size up to a maximum
    const size_t MAX_BLOCK_SIZE = 100000;
    return std::min(block_size_ * 2, MAX_BLOCK_SIZE);
}

// ThreadLocalIntersectionPool implementation

ThreadLocalIntersectionPool& ThreadLocalIntersectionPool::get_instance() {
    static thread_local ThreadLocalIntersectionPool instance;
    return instance;
}

ThreadLocalIntersectionPool::ThreadLocalIntersectionPool() {
    // Initialize thread-local pool with smaller capacity
    global_pool_fallback_ = std::make_unique<IntersectionMemoryPool>(1000);
    local_pool_.reserve(100);
}

ThreadLocalIntersectionPool::~ThreadLocalIntersectionPool() {
    clear();
}

geometry::TrianglePlaneIntersection* ThreadLocalIntersectionPool::allocate() {
    if (!local_pool_.empty()) {
        auto* obj = local_pool_.back();
        local_pool_.pop_back();
        return obj;
    }

    // Fallback to global pool
    return global_pool_fallback_->allocate();
}

void ThreadLocalIntersectionPool::deallocate(geometry::TrianglePlaneIntersection* obj) {
    if (!obj) return;

    // Reset object
    *obj = geometry::TrianglePlaneIntersection();

    // Add to local pool if not full
    if (local_pool_.size() < local_pool_.capacity()) {
        local_pool_.push_back(obj);
    } else {
        // Return to global pool
        global_pool_fallback_->deallocate(obj);
    }
}

void ThreadLocalIntersectionPool::clear() {
    // Return all local objects to global pool
    global_pool_fallback_->deallocate_array(local_pool_);
    local_pool_.clear();
}

// LineSegmentMemoryPool implementation

LineSegmentMemoryPool::LineSegmentMemoryPool(size_t initial_capacity)
    : initial_capacity_(initial_capacity), block_size_(initial_capacity),
      total_allocations_(0), total_deallocations_(0) {

    allocate_block(initial_capacity_);
}

geometry::LineSegment2D* LineSegmentMemoryPool::allocate() {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    total_allocations_++;

    if (!free_segments_.empty()) {
        auto* seg = free_segments_.back();
        free_segments_.pop_back();
        return seg;
    }

    if (free_segments_.empty()) {
        allocate_block(block_size_);
    }

    if (!free_segments_.empty()) {
        auto* seg = free_segments_.back();
        free_segments_.pop_back();
        return seg;
    }

    return new geometry::LineSegment2D();
}

void LineSegmentMemoryPool::deallocate(geometry::LineSegment2D* obj) {
    if (!obj) return;

    std::lock_guard<std::mutex> lock(pool_mutex_);

    total_deallocations_++;

    *obj = geometry::LineSegment2D(); // Reset
    free_segments_.push_back(obj);
}

void LineSegmentMemoryPool::clear() {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    segment_blocks_.clear();
    free_segments_.clear();

    utils::Logger::instance().info("🧹 Line segment memory pool cleared");
}

std::string LineSegmentMemoryPool::get_statistics() const {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    std::ostringstream oss;

    oss << "Line Segment Memory Pool Statistics:\n";
    oss << "  Free segments: " << free_segments_.size() << "\n";
    oss << "  Total allocations: " << total_allocations_ << "\n";
    oss << "  Total deallocations: " << total_deallocations_ << "\n";
    oss << "  Block size: " << block_size_ << "\n";
    oss << "  Memory blocks: " << segment_blocks_.size() << "\n";

    return oss.str();
}

void LineSegmentMemoryPool::allocate_block(size_t block_size) {
    try {
        auto block = std::make_unique<geometry::LineSegment2D[]>(block_size);
        segment_blocks_.push_back(std::move(block));

        auto* block_ptr = segment_blocks_.back().get();
        for (size_t i = 0; i < block_size; ++i) {
            free_segments_.push_back(&block_ptr[i]);
        }

        utils::Logger::instance().debug("📦 Allocated line segment block: " +
                                         std::to_string(block_size) + " segments");
    } catch (const std::bad_alloc& e) {
        utils::Logger::instance().error("💥 Failed to allocate line segment block: " + std::string(e.what()));
    }
}

// IntersectionMemoryManager implementation

IntersectionMemoryManager& IntersectionMemoryManager::get_instance() {
    static IntersectionMemoryManager instance;
    return instance;
}

IntersectionMemoryManager::IntersectionMemoryManager()
    : initialized_(false) {}

IntersectionMemoryManager::~IntersectionMemoryManager() {
    clear_all();
}

void IntersectionMemoryManager::initialize(size_t intersection_pool_size, size_t segment_pool_size) {
    std::lock_guard<std::mutex> lock(init_mutex_);

    if (initialized_) {
        return;
    }

    intersection_pool_ = std::make_unique<IntersectionMemoryPool>(intersection_pool_size);
    segment_pool_ = std::make_unique<LineSegmentMemoryPool>(segment_pool_size);

    initialized_ = true;

    utils::Logger::instance().info("✅ Memory manager initialized with " +
                                  std::to_string(intersection_pool_size) + " intersection objects and " +
                                  std::to_string(segment_pool_size) + " segment objects");
}

std::string IntersectionMemoryManager::get_statistics() const {
    std::lock_guard<std::mutex> lock(init_mutex_);

    std::ostringstream oss;

    oss << "Intersection Memory Manager Statistics:\n";
    oss << "  Initialized: " << (initialized_ ? "Yes" : "No") << "\n\n";

    if (initialized_) {
        oss << intersection_pool_->get_statistics() << "\n";
        oss << segment_pool_->get_statistics() << "\n";
        oss << "Thread-local pool size: " <<
            ThreadLocalIntersectionPool::get_instance().get_pool_size() << "\n";
    }

    return oss.str();
}

void IntersectionMemoryManager::clear_all() {
    std::lock_guard<std::mutex> lock(init_mutex_);

    if (intersection_pool_) {
        intersection_pool_->clear();
    }

    if (segment_pool_) {
        segment_pool_->clear();
    }

    // Clear thread-local pool for current thread
    ThreadLocalIntersectionPool::get_instance().clear();

    utils::Logger::instance().info("🧹 All memory pools cleared");
}

} // namespace memory
} // namespace turbo_snail