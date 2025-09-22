#pragma once

#include <memory>
#include <vector>
#include <cstddef>
#include <string>
#include <type_traits>

namespace turbo_snail::utils {

/**
 * @brief High-performance memory pool for objects of type T
 *
 * This memory pool pre-allocates contiguous memory blocks to reduce
 * allocation overhead and improve cache locality.
 *
 * @tparam T Type of objects to manage
 * @tparam InitialSize Initial number of objects to pre-allocate
 * @tparam GrowthFactor How much to grow the pool when exhausted
 */
template <typename T, size_t InitialSize = 1024, size_t GrowthFactor = 2>
class MemoryPool {
public:
    static_assert(std::is_trivially_destructible_v<T> ||
                 std::is_destructible_v<T>, "T must be destructible");

    MemoryPool() : next_free_index_(0) {
        grow_pool(InitialSize);
    }

    ~MemoryPool() {
        for (auto& chunk : chunks_) {
            for (size_t i = 0; i < chunk_size_; ++i) {
                chunk[i].~T();
            }
        }
    }

    // Delete copy operations to prevent issues
    MemoryPool(const MemoryPool&) = delete;
    MemoryPool& operator=(const MemoryPool&) = delete;

    /**
     * @brief Allocate an object with constructor arguments
     * @tparam Args Constructor argument types
     * @param args Constructor arguments
     * @return Pointer to allocated object
     */
    template <typename... Args>
    T* allocate(Args&&... args) {
        if (next_free_index_ >= current_capacity_) {
            grow_pool(current_capacity_ * GrowthFactor);
        }

        void* ptr = &chunks_.back()[next_free_index_];
        T* obj = new (ptr) T(std::forward<Args>(args)...);
        next_free_index_++;

        return obj;
    }

    /**
     * @brief Allocate an uninitialized object
     * @return Pointer to allocated object
     */
    T* allocate_uninitialized() {
        if (next_free_index_ >= current_capacity_) {
            grow_pool(current_capacity_ * GrowthFactor);
        }

        void* ptr = &chunks_.back()[next_free_index_];
        T* obj = new (ptr) T();  // Default construct
        next_free_index_++;

        return obj;
    }

    /**
     * @brief Reset the pool (reclaim all allocated objects)
     */
    void reset() {
        next_free_index_ = 0;
    }

    /**
     * @brief Get the number of currently allocated objects
     */
    size_t size() const {
        return next_free_index_;
    }

    /**
     * @brief Get the total capacity of the pool
     */
    size_t capacity() const {
        return current_capacity_;
    }

    /**
     * @brief Get memory usage statistics
     */
    struct Stats {
        size_t total_objects;
        size_t active_objects;
        size_t memory_used_bytes;
        size_t memory_capacity_bytes;
    };

    Stats get_stats() const {
        Stats stats{};
        stats.total_objects = current_capacity_;
        stats.active_objects = next_free_index_;
        stats.memory_used_bytes = next_free_index_ * sizeof(T);
        stats.memory_capacity_bytes = current_capacity_ * sizeof(T);
        return stats;
    }

private:
    void grow_pool(size_t new_size) {
        chunks_.emplace_back(std::make_unique<T[]>(new_size));
        chunk_size_ = new_size;
        current_capacity_ += new_size;
        next_free_index_ = current_capacity_ - new_size;  // Start of new chunk
    }

    std::vector<std::unique_ptr<T[]>> chunks_;
    size_t chunk_size_ = InitialSize;
    size_t current_capacity_ = 0;
    size_t next_free_index_ = 0;
};

// Legacy compatibility
template<typename T>
class LegacyMemoryPool {
public:
    explicit LegacyMemoryPool(size_t initial_capacity = 1024)
        : capacity_(initial_capacity) {
        pool_.reserve(capacity_);
    }

    ~LegacyMemoryPool() {
        clear();
    }

    template<typename... Args>
    T* allocate(Args&&... args) {
        if (!free_list_.empty()) {
            T* ptr = free_list_.back();
            free_list_.pop_back();
            new(ptr) T(std::forward<Args>(args)...);
            return ptr;
        }

        pool_.emplace_back(std::forward<Args>(args)...);
        return &pool_.back();
    }

    void deallocate(T* ptr) {
        if (ptr == nullptr) return;
        ptr->~T();
        free_list_.push_back(ptr);
    }

    void clear() {
        pool_.clear();
        free_list_.clear();
    }

    size_t size() const {
        return pool_.size();
    }

    size_t available() const {
        return free_list_.size();
    }

private:
    std::vector<T> pool_;
    std::vector<T*> free_list_;
    size_t capacity_;
};

// Specialized memory pool for raw memory blocks
class RawMemoryPool {
public:
    explicit RawMemoryPool(size_t block_size, size_t initial_blocks = 64)
        : block_size_(block_size), capacity_(initial_blocks) {
        expand_pool();
    }

    ~RawMemoryPool() {
        for (void* block : all_blocks_) {
            std::free(block);
        }
    }

    void* allocate() {
        if (free_blocks_.empty()) {
            expand_pool();
        }

        void* block = free_blocks_.back();
        free_blocks_.pop_back();
        return block;
    }

    void deallocate(void* ptr) {
        if (ptr != nullptr) {
            free_blocks_.push_back(ptr);
        }
    }

    size_t block_size() const {
        return block_size_;
    }

    size_t total_blocks() const {
        return all_blocks_.size();
    }

    size_t available_blocks() const {
        return free_blocks_.size();
    }

private:
    void expand_pool() {
        size_t new_blocks = capacity_;

        for (size_t i = 0; i < new_blocks; ++i) {
            void* block = std::malloc(block_size_);
            if (block == nullptr) {
                throw std::bad_alloc();
            }

            all_blocks_.push_back(block);
            free_blocks_.push_back(block);
        }

        capacity_ *= 2;
    }

    size_t block_size_;
    size_t capacity_;
    std::vector<void*> all_blocks_;
    std::vector<void*> free_blocks_;
};

/**
 * @brief String builder for efficient string concatenation
 */
class StringBuilder {
public:
    explicit StringBuilder(size_t initial_capacity = 256) {
        buffer_.reserve(initial_capacity);
    }

    StringBuilder& append(const std::string& str) {
        buffer_.append(str);
        return *this;
    }

    StringBuilder& append(const char* str) {
        buffer_.append(str);
        return *this;
    }

    StringBuilder& append(int value) {
        buffer_.append(std::to_string(value));
        return *this;
    }

    StringBuilder& append(double value) {
        buffer_.append(std::to_string(value));
        return *this;
    }

    StringBuilder& append(size_t value) {
        buffer_.append(std::to_string(value));
        return *this;
    }

    std::string str() const {
        return buffer_;
    }

    void clear() {
        buffer_.clear();
    }

    size_t size() const {
        return buffer_.size();
    }

    size_t capacity() const {
        return buffer_.capacity();
    }

private:
    std::string buffer_;
};

} // namespace turbo_snail::utils