#pragma once

#include <memory>
#include <vector>
#include <cstddef>

namespace turbo_snail::utils {

// Simple memory pool for frequent allocations/deallocations
template<typename T>
class MemoryPool {
public:
    explicit MemoryPool(size_t initial_capacity = 1024) 
        : capacity_(initial_capacity) {
        pool_.reserve(capacity_);
    }
    
    ~MemoryPool() {
        // Clear all allocated objects
        clear();
    }
    
    // Allocate object with constructor arguments
    template<typename... Args>
    T* allocate(Args&&... args) {
        if (!free_list_.empty()) {
            // Reuse from free list
            T* ptr = free_list_.back();
            free_list_.pop_back();
            new(ptr) T(std::forward<Args>(args)...);
            return ptr;
        }
        
        // Allocate new object
        pool_.emplace_back(std::forward<Args>(args)...);
        return &pool_.back();
    }
    
    // Deallocate object (return to free list)
    void deallocate(T* ptr) {
        if (ptr == nullptr) return;
        
        // Call destructor
        ptr->~T();
        
        // Add to free list for reuse
        free_list_.push_back(ptr);
    }
    
    // Clear all objects
    void clear() {
        pool_.clear();
        free_list_.clear();
    }
    
    // Get current pool size
    size_t size() const {
        return pool_.size();
    }
    
    // Get number of available objects in free list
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
        
        // Allocate initial memory
        expand_pool();
    }
    
    ~RawMemoryPool() {
        // Free all allocated memory
        for (void* block : all_blocks_) {
            std::free(block);
        }
    }
    
    // Allocate a memory block
    void* allocate() {
        if (free_blocks_.empty()) {
            expand_pool();
        }
        
        void* block = free_blocks_.back();
        free_blocks_.pop_back();
        return block;
    }
    
    // Deallocate a memory block
    void deallocate(void* ptr) {
        if (ptr != nullptr) {
            free_blocks_.push_back(ptr);
        }
    }
    
    // Get block size
    size_t block_size() const {
        return block_size_;
    }
    
    // Get number of allocated blocks
    size_t total_blocks() const {
        return all_blocks_.size();
    }
    
    // Get number of available blocks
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
        
        // Double capacity for next expansion
        capacity_ *= 2;
    }
    
    size_t block_size_;
    size_t capacity_;
    std::vector<void*> all_blocks_;
    std::vector<void*> free_blocks_;
};

} // namespace turbo_snail::utils