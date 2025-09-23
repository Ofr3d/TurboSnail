/**
 * @file geometric_memory_pools_optimized.cpp
 * @brief Implementation of high-performance typed memory pools for geometric objects
 */

#include "geometric_memory_pools_optimized.hpp"
#include "../utils/logging.hpp"
#include "../utils/memory_monitor.hpp"
#include <algorithm>
#include <cstring>

namespace turbo_snail {
namespace performance {

// OptimizedPoint3DPool implementation
OptimizedPoint3DPool::OptimizedPoint3DPool() : current_block_(nullptr) {
    current_block_ = allocate_block(POINT3D_POOL_SIZE);
    all_blocks_.push_back(current_block_);
}

OptimizedPoint3DPool::~OptimizedPoint3DPool() {
    clear();
}

geometry::Point3D* OptimizedPoint3DPool::allocate(double x, double y, double z) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!free_list_.empty()) {
        geometry::Point3D* point = free_list_.back();
        free_list_.pop_back();
        *point = geometry::Point3D(x, y, z);
        currently_used_.fetch_add(1);
        allocation_count_.fetch_add(1);
        update_statistics();
        return point;
    }

    if (current_block_->used >= current_block_->capacity) {
        current_block_ = allocate_block(POINT3D_POOL_SIZE);
        all_blocks_.push_back(current_block_);
    }

    geometry::Point3D* point = &current_block_->data[current_block_->used++];
    *point = geometry::Point3D(x, y, z);
    currently_used_.fetch_add(1);
    allocation_count_.fetch_add(1);
    update_statistics();

    return point;
}

geometry::Point3D* OptimizedPoint3DPool::allocate_uninitialized() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!free_list_.empty()) {
        geometry::Point3D* point = free_list_.back();
        free_list_.pop_back();
        currently_used_.fetch_add(1);
        allocation_count_.fetch_add(1);
        update_statistics();
        return point;
    }

    if (current_block_->used >= current_block_->capacity) {
        current_block_ = allocate_block(POINT3D_POOL_SIZE);
        all_blocks_.push_back(current_block_);
    }

    geometry::Point3D* point = &current_block_->data[current_block_->used++];
    currently_used_.fetch_add(1);
    allocation_count_.fetch_add(1);
    update_statistics();

    return point;
}

geometry::Point3D* OptimizedPoint3DPool::allocate_array(size_t count) {
    size_t aligned_count = memory::AlignmentUtils::align_size(count, GEOMETRY_ALIGNMENT / sizeof(geometry::Point3D));
    void* memory = _aligned_malloc(aligned_count * sizeof(geometry::Point3D), GEOMETRY_ALIGNMENT);

    if (!memory) {
        throw std::bad_alloc();
    }

    total_allocated_.fetch_add(aligned_count);
    currently_used_.fetch_add(aligned_count);
    allocation_count_.fetch_add(1);
    update_statistics();

    return static_cast<geometry::Point3D*>(memory);
}

void OptimizedPoint3DPool::deallocate(geometry::Point3D* point) {
    if (!point) return;

    std::lock_guard<std::mutex> lock(mutex_);
    free_list_.push_back(point);
    currently_used_.fetch_sub(1);
    deallocation_count_.fetch_add(1);
}

void OptimizedPoint3DPool::deallocate_array(geometry::Point3D* array, size_t count) {
    if (!array || count == 0) return;

    size_t aligned_count = memory::AlignmentUtils::align_size(count, GEOMETRY_ALIGNMENT / sizeof(geometry::Point3D));
    _aligned_free(array);
    currently_used_.fetch_sub(aligned_count);
    deallocation_count_.fetch_add(1);
}

OptimizedPoint3DPool::PoolStats OptimizedPoint3DPool::get_stats() const {
    std::lock_guard<std::mutex> lock(mutex_);

    size_t total_memory = 0;
    for (const auto& block : all_blocks_) {
        total_memory += block->capacity * sizeof(geometry::Point3D);
    }

    double fragmentation_ratio = 0.0;
    if (currently_used_.load() > 0) {
        fragmentation_ratio = static_cast<double>(free_list_.size()) / currently_used_.load();
    }

    return PoolStats{
        total_allocated_.load(),
        currently_used_.load(),
        free_list_.size(),
        total_memory,
        peak_usage_.load(),
        fragmentation_ratio
    };
}

void OptimizedPoint3DPool::prefetch_cache(const geometry::Point3D* objects, size_t count) {
    // Prefetch data into L1 cache using SIMD prefetch instructions
    for (size_t i = 0; i < count; ++i) {
        // Prefetch next cache line
        const char* ptr = reinterpret_cast<const char*>(&objects[i]);
        _mm_prefetch(ptr + 64, _MM_HINT_T0);  // Prefetch to L1 cache
    }
}

void OptimizedPoint3DPool::clear() {
    std::lock_guard<std::mutex> lock(mutex_);

    for (auto* block : all_blocks_) {
        free_block(block);
    }

    all_blocks_.clear();
    free_list_.clear();
    current_block_ = nullptr;

    total_allocated_.store(0);
    currently_used_.store(0);
    peak_usage_.store(0);
    allocation_count_.store(0);
    deallocation_count_.store(0);
}

OptimizedPoint3DPool::Point3DBlock* OptimizedPoint3DPool::allocate_block(size_t size) {
    void* memory = _aligned_malloc(size * sizeof(geometry::Point3D), GEOMETRY_ALIGNMENT);
    if (!memory) {
        throw std::bad_alloc();
    }

    Point3DBlock* block = new Point3DBlock();
    block->data = static_cast<geometry::Point3D*>(memory);
    block->capacity = size;
    block->used = 0;
    block->next = nullptr;

    return block;
}

void OptimizedPoint3DPool::free_block(Point3DBlock* block) {
    if (block) {
        _aligned_free(block->data);
        delete block;
    }
}

void OptimizedPoint3DPool::update_statistics() {
    size_t current = currently_used_.load();
    size_t peak = peak_usage_.load();
    while (current > peak && !peak_usage_.compare_exchange_weak(peak, current)) {
        peak = peak_usage_.load();
    }
}

// OptimizedTrianglePool implementation
OptimizedTrianglePool::OptimizedTrianglePool() : current_block_(nullptr) {
    current_block_ = allocate_block(TRIANGLE_POOL_SIZE);
    all_blocks_.push_back(current_block_);
}

OptimizedTrianglePool::~OptimizedTrianglePool() {
    clear();
}

geometry::Triangle* OptimizedTrianglePool::allocate(const geometry::Point3D& v0,
                                                    const geometry::Point3D& v1,
                                                    const geometry::Point3D& v2) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!free_list_.empty()) {
        geometry::Triangle* triangle = free_list_.back();
        free_list_.pop_back();
        triangle->vertices[0] = v0;
        triangle->vertices[1] = v1;
        triangle->vertices[2] = v2;
        triangle->v1 = v0;
        triangle->v2 = v1;
        triangle->v3 = v2;
        triangle->calculate_normal();
        currently_used_.fetch_add(1);
        allocation_count_.fetch_add(1);
        update_statistics();
        return triangle;
    }

    if (current_block_->used >= current_block_->capacity) {
        current_block_ = allocate_block(TRIANGLE_POOL_SIZE);
        all_blocks_.push_back(current_block_);
    }

    geometry::Triangle* triangle = &current_block_->data[current_block_->used++];
    triangle->vertices[0] = v0;
    triangle->vertices[1] = v1;
    triangle->vertices[2] = v2;
    triangle->v1 = v0;
    triangle->v2 = v1;
    triangle->v3 = v2;
    triangle->calculate_normal();
    currently_used_.fetch_add(1);
    allocation_count_.fetch_add(1);
    update_statistics();

    return triangle;
}

geometry::Triangle* OptimizedTrianglePool::allocate_uninitialized() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!free_list_.empty()) {
        geometry::Triangle* triangle = free_list_.back();
        free_list_.pop_back();
        currently_used_.fetch_add(1);
        allocation_count_.fetch_add(1);
        update_statistics();
        return triangle;
    }

    if (current_block_->used >= current_block_->capacity) {
        current_block_ = allocate_block(TRIANGLE_POOL_SIZE);
        all_blocks_.push_back(current_block_);
    }

    geometry::Triangle* triangle = &current_block_->data[current_block_->used++];
    currently_used_.fetch_add(1);
    allocation_count_.fetch_add(1);
    update_statistics();

    return triangle;
}

geometry::Triangle* OptimizedTrianglePool::allocate_array(size_t count) {
    size_t aligned_count = memory::AlignmentUtils::align_size(count, GEOMETRY_ALIGNMENT / sizeof(geometry::Triangle));
    void* memory = _aligned_malloc(aligned_count * sizeof(geometry::Triangle), GEOMETRY_ALIGNMENT);

    if (!memory) {
        throw std::bad_alloc();
    }

    total_allocated_.fetch_add(aligned_count);
    currently_used_.fetch_add(aligned_count);
    allocation_count_.fetch_add(1);
    update_statistics();

    return static_cast<geometry::Triangle*>(memory);
}

void OptimizedTrianglePool::deallocate(geometry::Triangle* triangle) {
    if (!triangle) return;

    std::lock_guard<std::mutex> lock(mutex_);
    free_list_.push_back(triangle);
    currently_used_.fetch_sub(1);
    deallocation_count_.fetch_add(1);
}

void OptimizedTrianglePool::deallocate_array(geometry::Triangle* array, size_t count) {
    if (!array || count == 0) return;

    size_t aligned_count = memory::AlignmentUtils::align_size(count, GEOMETRY_ALIGNMENT / sizeof(geometry::Triangle));
    _aligned_free(array);
    currently_used_.fetch_sub(aligned_count);
    deallocation_count_.fetch_add(1);
}

OptimizedTrianglePool::PoolStats OptimizedTrianglePool::get_stats() const {
    std::lock_guard<std::mutex> lock(mutex_);

    size_t total_memory = 0;
    for (const auto& block : all_blocks_) {
        total_memory += block->capacity * sizeof(geometry::Triangle);
    }

    double fragmentation_ratio = 0.0;
    if (currently_used_.load() > 0) {
        fragmentation_ratio = static_cast<double>(free_list_.size()) / currently_used_.load();
    }

    return PoolStats{
        total_allocated_.load(),
        currently_used_.load(),
        free_list_.size(),
        total_memory,
        peak_usage_.load(),
        fragmentation_ratio
    };
}

void OptimizedTrianglePool::prefetch_cache_with_normals(const geometry::Triangle* triangles, size_t count) {
    // Prefetch triangle data and normals into cache
    for (size_t i = 0; i < count; ++i) {
        const char* ptr = reinterpret_cast<const char*>(&triangles[i]);
        _mm_prefetch(ptr, _MM_HINT_T0);          // Prefetch triangle vertices
        _mm_prefetch(ptr + 64, _MM_HINT_T0);      // Prefetch normal data
    }
}

void OptimizedTrianglePool::clear() {
    std::lock_guard<std::mutex> lock(mutex_);

    for (auto* block : all_blocks_) {
        free_block(block);
    }

    all_blocks_.clear();
    free_list_.clear();
    current_block_ = nullptr;

    total_allocated_.store(0);
    currently_used_.store(0);
    peak_usage_.store(0);
    allocation_count_.store(0);
    deallocation_count_.store(0);
}

OptimizedTrianglePool::TriangleBlock* OptimizedTrianglePool::allocate_block(size_t size) {
    void* memory = _aligned_malloc(size * sizeof(geometry::Triangle), GEOMETRY_ALIGNMENT);
    if (!memory) {
        throw std::bad_alloc();
    }

    TriangleBlock* block = new TriangleBlock();
    block->data = static_cast<geometry::Triangle*>(memory);
    block->capacity = size;
    block->used = 0;
    block->next = nullptr;

    return block;
}

void OptimizedTrianglePool::free_block(TriangleBlock* block) {
    if (block) {
        _aligned_free(block->data);
        delete block;
    }
}

void OptimizedTrianglePool::update_statistics() {
    size_t current = currently_used_.load();
    size_t peak = peak_usage_.load();
    while (current > peak && !peak_usage_.compare_exchange_weak(peak, current)) {
        peak = peak_usage_.load();
    }
}

// OptimizedVector2DPool implementation (simplified - similar to Point3DPool)
OptimizedVector2DPool::OptimizedVector2DPool() : current_block_(nullptr) {
    current_block_ = allocate_block(VECTOR2D_POOL_SIZE);
    all_blocks_.push_back(current_block_);
}

OptimizedVector2DPool::~OptimizedVector2DPool() {
    clear();
}

geometry::Vector2D* OptimizedVector2DPool::allocate(double x, double y) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!free_list_.empty()) {
        geometry::Vector2D* vector = free_list_.back();
        free_list_.pop_back();
        *vector = geometry::Vector2D(x, y);
        currently_used_.fetch_add(1);
        allocation_count_.fetch_add(1);
        update_statistics();
        return vector;
    }

    if (current_block_->used >= current_block_->capacity) {
        current_block_ = allocate_block(VECTOR2D_POOL_SIZE);
        all_blocks_.push_back(current_block_);
    }

    geometry::Vector2D* vector = &current_block_->data[current_block_->used++];
    *vector = geometry::Vector2D(x, y);
    currently_used_.fetch_add(1);
    allocation_count_.fetch_add(1);
    update_statistics();

    return vector;
}

geometry::Vector2D* OptimizedVector2DPool::allocate_uninitialized() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!free_list_.empty()) {
        geometry::Vector2D* vector = free_list_.back();
        free_list_.pop_back();
        currently_used_.fetch_add(1);
        allocation_count_.fetch_add(1);
        update_statistics();
        return vector;
    }

    if (current_block_->used >= current_block_->capacity) {
        current_block_ = allocate_block(VECTOR2D_POOL_SIZE);
        all_blocks_.push_back(current_block_);
    }

    geometry::Vector2D* vector = &current_block_->data[current_block_->used++];
    currently_used_.fetch_add(1);
    allocation_count_.fetch_add(1);
    update_statistics();

    return vector;
}

geometry::Vector2D* OptimizedVector2DPool::allocate_array(size_t count) {
    size_t aligned_count = memory::AlignmentUtils::align_size(count, GEOMETRY_ALIGNMENT / sizeof(geometry::Vector2D));
    void* memory = _aligned_malloc(aligned_count * sizeof(geometry::Vector2D), GEOMETRY_ALIGNMENT);

    if (!memory) {
        throw std::bad_alloc();
    }

    total_allocated_.fetch_add(aligned_count);
    currently_used_.fetch_add(aligned_count);
    allocation_count_.fetch_add(1);
    update_statistics();

    return static_cast<geometry::Vector2D*>(memory);
}

void OptimizedVector2DPool::deallocate(geometry::Vector2D* vector) {
    if (!vector) return;

    std::lock_guard<std::mutex> lock(mutex_);
    free_list_.push_back(vector);
    currently_used_.fetch_sub(1);
    deallocation_count_.fetch_add(1);
}

void OptimizedVector2DPool::deallocate_array(geometry::Vector2D* array, size_t count) {
    if (!array || count == 0) return;

    size_t aligned_count = memory::AlignmentUtils::align_size(count, GEOMETRY_ALIGNMENT / sizeof(geometry::Vector2D));
    _aligned_free(array);
    currently_used_.fetch_sub(aligned_count);
    deallocation_count_.fetch_add(1);
}

OptimizedVector2DPool::PoolStats OptimizedVector2DPool::get_stats() const {
    std::lock_guard<std::mutex> lock(mutex_);

    size_t total_memory = 0;
    for (const auto& block : all_blocks_) {
        total_memory += block->capacity * sizeof(geometry::Vector2D);
    }

    double fragmentation_ratio = 0.0;
    if (currently_used_.load() > 0) {
        fragmentation_ratio = static_cast<double>(free_list_.size()) / currently_used_.load();
    }

    return PoolStats{
        total_allocated_.load(),
        currently_used_.load(),
        free_list_.size(),
        total_memory,
        peak_usage_.load(),
        fragmentation_ratio
    };
}

void OptimizedVector2DPool::clear() {
    std::lock_guard<std::mutex> lock(mutex_);

    for (auto* block : all_blocks_) {
        free_block(block);
    }

    all_blocks_.clear();
    free_list_.clear();
    current_block_ = nullptr;

    total_allocated_.store(0);
    currently_used_.store(0);
    peak_usage_.store(0);
    allocation_count_.store(0);
    deallocation_count_.store(0);
}

OptimizedVector2DPool::Vector2DBlock* OptimizedVector2DPool::allocate_block(size_t size) {
    void* memory = _aligned_malloc(size * sizeof(geometry::Vector2D), GEOMETRY_ALIGNMENT);
    if (!memory) {
        throw std::bad_alloc();
    }

    Vector2DBlock* block = new Vector2DBlock();
    block->data = static_cast<geometry::Vector2D*>(memory);
    block->capacity = size;
    block->used = 0;
    block->next = nullptr;

    return block;
}

void OptimizedVector2DPool::free_block(Vector2DBlock* block) {
    if (block) {
        _aligned_free(block->data);
        delete block;
    }
}

void OptimizedVector2DPool::update_statistics() {
    size_t current = currently_used_.load();
    size_t peak = peak_usage_.load();
    while (current > peak && !peak_usage_.compare_exchange_weak(peak, current)) {
        peak = peak_usage_.load();
    }
}

// OptimizedPolygonPool implementation
OptimizedPolygonPool::OptimizedPolygonPool() {
    expand_pool();
}

OptimizedPolygonPool::~OptimizedPolygonPool() {
    clear();
}

geometry::Polygon* OptimizedPolygonPool::allocate_polygon(size_t estimated_capacity) {
    std::lock_guard<std::mutex> lock(mutex_);

    PolygonData* polygon_data = find_free_polygon(estimated_capacity);
    if (!polygon_data) {
        expand_pool();
        polygon_data = find_free_polygon(estimated_capacity);
    }

    if (polygon_data) {
        polygon_data->polygon->clear();
        if (estimated_capacity > 0) {
            polygon_data->polygon->reserve(estimated_capacity);
        }
        polygon_data->in_use = true;
        active_polygons_.fetch_add(1);
        total_polygons_.fetch_add(1);
    }

    return polygon_data ? polygon_data->polygon : nullptr;
}

bool OptimizedPolygonPool::resize_polygon(geometry::Polygon* polygon, size_t new_capacity) {
    std::lock_guard<std::mutex> lock(mutex_);

    for (auto& poly_data : polygons_) {
        if (poly_data.polygon == polygon && poly_data.in_use) {
            if (new_capacity > poly_data.capacity) {
                // Need to reallocate
                geometry::Polygon* new_polygon = allocate_polygon(new_capacity);
                if (!new_polygon) return false;

                *new_polygon = std::move(*polygon);
                poly_data.in_use = false;
                active_polygons_.fetch_sub(1);
                return true;
            }
            return true;
        }
    }

    return false;
}

void OptimizedPolygonPool::deallocate_polygon(geometry::Polygon* polygon) {
    if (!polygon) return;

    std::lock_guard<std::mutex> lock(mutex_);

    for (auto& poly_data : polygons_) {
        if (poly_data.polygon == polygon && poly_data.in_use) {
            poly_data.in_use = false;
            active_polygons_.fetch_sub(1);
            total_points_.fetch_sub(polygon->size());
            free_list_.push_back(&poly_data - polygons_.data());
            break;
        }
    }
}

OptimizedPolygonPool::PolygonPoolStats OptimizedPolygonPool::get_stats() const {
    std::lock_guard<std::mutex> lock(mutex_);

    size_t total_memory = 0;
    for (const auto& poly_data : polygons_) {
        total_memory += poly_data.capacity * sizeof(geometry::Point2D) + sizeof(geometry::Polygon);
    }

    double avg_points = 0.0;
    if (active_polygons_.load() > 0) {
        avg_points = static_cast<double>(total_points_.load()) / active_polygons_.load();
    }

    return PolygonPoolStats{
        total_polygons_.load(),
        active_polygons_.load(),
        total_points_.load(),
        total_memory,
        avg_points
    };
}

void OptimizedPolygonPool::clear() {
    std::lock_guard<std::mutex> lock(mutex_);

    for (auto& poly_data : polygons_) {
        delete poly_data.polygon;
    }

    polygons_.clear();
    free_list_.clear();

    total_polygons_.store(0);
    active_polygons_.store(0);
    total_points_.store(0);
}

void OptimizedPolygonPool::expand_pool() {
    constexpr size_t expand_size = POLYGON_POOL_SIZE / 4; // Expand by 1/4 of pool size

    for (size_t i = 0; i < expand_size; ++i) {
        size_t capacity = 50 + (i * 10); // Varying capacities
        geometry::Polygon* polygon = new geometry::Polygon();
        polygon->reserve(capacity);

        polygons_.push_back({polygon, capacity, false});
        free_list_.push_back(polygons_.size() - 1);
    }
}

OptimizedPolygonPool::PolygonData* OptimizedPolygonPool::find_free_polygon(size_t required_capacity) {
    // Find first free polygon with sufficient capacity
    for (size_t index : free_list_) {
        if (index < polygons_.size() && !polygons_[index].in_use &&
            polygons_[index].capacity >= required_capacity) {
            // Remove from free list
            auto it = std::find(free_list_.begin(), free_list_.end(), index);
            if (it != free_list_.end()) {
                free_list_.erase(it);
            }
            return &polygons_[index];
        }
    }
    return nullptr;
}

// OptimizedBVHNodePool implementation
OptimizedBVHNodePool::OptimizedBVHNodePool() : current_block_(nullptr) {
    current_block_ = allocate_block(BVH_NODE_POOL_SIZE);
    all_blocks_.push_back(current_block_);
}

OptimizedBVHNodePool::~OptimizedBVHNodePool() {
    clear();
}

OptimizedBVHNodePool::BVHNode* OptimizedBVHNodePool::allocate_node() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!free_list_.empty()) {
        BVHNode* node = free_list_.back();
        free_list_.pop_back();
        // Reset node
        new (node) BVHNode();
        currently_used_.fetch_add(1);
        allocation_count_.fetch_add(1);
        update_statistics();
        return node;
    }

    if (current_block_->used >= current_block_->capacity) {
        current_block_ = allocate_block(BVH_NODE_POOL_SIZE);
        all_blocks_.push_back(current_block_);
    }

    BVHNode* node = &current_block_->data[current_block_->used++];
    new (node) BVHNode();
    currently_used_.fetch_add(1);
    allocation_count_.fetch_add(1);
    update_statistics();

    return node;
}

void OptimizedBVHNodePool::deallocate_node(BVHNode* node) {
    if (!node) return;

    // Recursively deallocate children
    if (node->left) {
        deallocate_node(node->left.get());
    }
    if (node->right) {
        deallocate_node(node->right.get());
    }

    std::lock_guard<std::mutex> lock(mutex_);
    free_list_.push_back(node);
    currently_used_.fetch_sub(1);
    deallocation_count_.fetch_add(1);
}

OptimizedBVHNodePool::PoolStats OptimizedBVHNodePool::get_stats() const {
    std::lock_guard<std::mutex> lock(mutex_);

    size_t total_memory = 0;
    for (const auto& block : all_blocks_) {
        total_memory += block->capacity * sizeof(BVHNode);
    }

    double fragmentation_ratio = 0.0;
    if (currently_used_.load() > 0) {
        fragmentation_ratio = static_cast<double>(free_list_.size()) / currently_used_.load();
    }

    return PoolStats{
        total_allocated_.load(),
        currently_used_.load(),
        free_list_.size(),
        total_memory,
        peak_usage_.load(),
        fragmentation_ratio
    };
}

void OptimizedBVHNodePool::clear() {
    std::lock_guard<std::mutex> lock(mutex_);

    for (auto* block : all_blocks_) {
        free_block(block);
    }

    all_blocks_.clear();
    free_list_.clear();
    current_block_ = nullptr;

    total_allocated_.store(0);
    currently_used_.store(0);
    peak_usage_.store(0);
    allocation_count_.store(0);
    deallocation_count_.store(0);
}

OptimizedBVHNodePool::BVHNodeBlock* OptimizedBVHNodePool::allocate_block(size_t size) {
    void* memory = _aligned_malloc(size * sizeof(BVHNode), GEOMETRY_ALIGNMENT);
    if (!memory) {
        throw std::bad_alloc();
    }

    BVHNodeBlock* block = new BVHNodeBlock();
    block->data = static_cast<BVHNode*>(memory);
    block->capacity = size;
    block->used = 0;
    block->next = nullptr;

    return block;
}

void OptimizedBVHNodePool::free_block(BVHNodeBlock* block) {
    if (block) {
        // Properly destruct all nodes in the block
        for (size_t i = 0; i < block->used; ++i) {
            block->data[i].~BVHNode();
        }
        _aligned_free(block->data);
        delete block;
    }
}

void OptimizedBVHNodePool::update_statistics() {
    size_t current = currently_used_.load();
    size_t peak = peak_usage_.load();
    while (current > peak && !peak_usage_.compare_exchange_weak(peak, current)) {
        peak = peak_usage_.load();
    }
}

// OptimizedGeometryFactory implementation
geometry::Point3D* OptimizedGeometryFactory::create_point(double x, double y, double z) {
    return get_manager().get_point_pool().allocate(x, y, z);
}

geometry::Triangle* OptimizedGeometryFactory::create_triangle(const geometry::Point3D& v0,
                                                            const geometry::Point3D& v1,
                                                            const geometry::Point3D& v2) {
    return get_manager().get_triangle_pool().allocate(v0, v1, v2);
}

geometry::Vector2D* OptimizedGeometryFactory::create_vector(double x, double y) {
    return get_manager().get_vector2d_pool().allocate(x, y);
}

geometry::Polygon* OptimizedGeometryFactory::create_polygon(size_t estimated_capacity) {
    return get_manager().get_polygon_pool().allocate_polygon(estimated_capacity);
}

OptimizedBVHNodePool::BVHNode* OptimizedGeometryFactory::create_bvh_node() {
    return get_manager().get_bvh_pool().allocate_node();
}

void OptimizedGeometryFactory::destroy_point(geometry::Point3D* point) {
    get_manager().get_point_pool().deallocate(point);
}

void OptimizedGeometryFactory::destroy_triangle(geometry::Triangle* triangle) {
    get_manager().get_triangle_pool().deallocate(triangle);
}

void OptimizedGeometryFactory::destroy_vector(geometry::Vector2D* vector) {
    get_manager().get_vector2d_pool().deallocate(vector);
}

void OptimizedGeometryFactory::destroy_polygon(geometry::Polygon* polygon) {
    get_manager().get_polygon_pool().deallocate_polygon(polygon);
}

void OptimizedGeometryFactory::destroy_bvh_node(OptimizedBVHNodePool::BVHNode* node) {
    get_manager().get_bvh_pool().deallocate_node(node);
}

void OptimizedGeometryFactory::batch_create_points(size_t count, geometry::Point3D** out_points) {
    for (size_t i = 0; i < count; ++i) {
        out_points[i] = create_point(0, 0, 0); // Uninitialized
    }
}

void OptimizedGeometryFactory::batch_create_triangles(size_t count, geometry::Triangle** out_triangles) {
    for (size_t i = 0; i < count; ++i) {
        out_triangles[i] = create_triangle(
            geometry::Point3D(), geometry::Point3D(), geometry::Point3D()
        ); // Uninitialized
    }
}

// OptimizedGeometricMemoryManager implementation
OptimizedGeometricMemoryManager& OptimizedGeometricMemoryManager::instance() {
    static OptimizedGeometricMemoryManager instance;
    return instance;
}

void OptimizedGeometricMemoryManager::clear_all_pools() {
    point_pool_.clear();
    triangle_pool_.clear();
    vector2d_pool_.clear();
    polygon_pool_.clear();
    bvh_pool_.clear();
}

OptimizedGeometricMemoryManager::CombinedStats OptimizedGeometricMemoryManager::get_combined_stats() const {
    return CombinedStats{
        point_pool_.get_stats(),
        triangle_pool_.get_stats(),
        vector2d_pool_.get_stats(),
        polygon_pool_.get_stats(),
        bvh_pool_.get_stats(),
        0, // total_memory_bytes (calculated below)
        0, // total_allocated_objects (calculated below)
        0.0 // overall_fragmentation_ratio (calculated below)
    };
}

void OptimizedGeometricMemoryManager::optimize_for_workload() {
    // Analyze current usage patterns and optimize pool sizes
    // This is a simplified implementation - in practice, you'd analyze usage patterns
    // and adjust pool sizes accordingly
}

void OptimizedGeometricMemoryManager::prefetch_workload_data() {
    // Prefetch commonly accessed data structures into cache
    // This would be based on workload analysis
}

} // namespace performance
} // namespace turbo_snail