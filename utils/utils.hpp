/**
 * @file utils.hpp
 * @brief Unified Utilities
 *
 * Consolidates all utility modules:
 * - logging.hpp/cpp
 * - math_utils.hpp/cpp
 * - memory_pool.hpp/cpp
 * - performance_timer.hpp/cpp
 * - error_handling.hpp/cpp
 */

#pragma once

#include <string>
#include <chrono>
#include <memory>
#include <vector>
#include <fstream>
#include <iostream>

namespace turbo_snail {
namespace utils {

// Logging system
class Logger {
public:
    enum class Level {
        DEBUG,
        INFO,
        WARNING,
        ERROR
    };

    static Logger& instance();

    void set_level(Level level);
    void debug(const std::string& message);
    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);

private:
    Logger() = default;
    Level m_current_level = Level::INFO;
    void log(Level level, const std::string& message);
    std::string level_to_string(Level level);
};

// Performance timer
class PerformanceTimer {
public:
    PerformanceTimer();
    void start();
    double elapsed_ms() const;
    double elapsed_seconds() const;
    void reset();

private:
    std::chrono::high_resolution_clock::time_point m_start_time;
    bool m_running = false;
};

// Memory pool for efficient allocation
template<typename T>
class MemoryPool {
public:
    MemoryPool(size_t initial_size = 1024);
    ~MemoryPool();

    T* allocate();
    void deallocate(T* ptr);
    void clear();

private:
    struct Block {
        T* data;
        Block* next;
    };

    Block* m_free_list = nullptr;
    std::vector<T*> m_blocks;
    size_t m_block_size;

    void expand();
};

// Error handling utilities
class ErrorHandling {
public:
    static void log_error(const std::string& context, const std::string& error);
    static void log_warning(const std::string& context, const std::string& warning);
    static bool check_file_exists(const std::string& filename);
    static bool check_directory_exists(const std::string& directory);
    static std::string get_last_error_message();
};

// Math utilities
class MathUtils {
public:
    template<typename T>
    static T clamp(T value, T min, T max) {
        return (value < min) ? min : (value > max) ? max : value;
    }

    template<typename T>
    static T lerp(T a, T b, T t) {
        return a + t * (b - a);
    }

    static float deg_to_rad(float degrees);
    static float rad_to_deg(float radians);
    static bool is_approximately_equal(float a, float b, float epsilon = 1e-6f);
    static float smooth_step(float edge0, float edge1, float x);
};

} // namespace utils
} // namespace turbo_snail

// Template implementations
namespace turbo_snail {
namespace utils {

template<typename T>
MemoryPool<T>::MemoryPool(size_t initial_size) : m_block_size(initial_size) {
    expand();
}

template<typename T>
MemoryPool<T>::~MemoryPool() {
    clear();
    for (auto* block : m_blocks) {
        delete[] block;
    }
}

template<typename T>
T* MemoryPool<T>::allocate() {
    if (!m_free_list) {
        expand();
    }

    Block* block = m_free_list;
    m_free_list = block->next;
    return block->data;
}

template<typename T>
void MemoryPool<T>::deallocate(T* ptr) {
    Block* block = reinterpret_cast<Block*>(ptr);
    block->next = m_free_list;
    m_free_list = block;
}

template<typename T>
void MemoryPool<T>::clear() {
    // Rebuild free list
    m_free_list = nullptr;
    for (auto* block : m_blocks) {
        Block* current = reinterpret_cast<Block*>(block);
        current->next = m_free_list;
        m_free_list = current;
    }
}

template<typename T>
void MemoryPool<T>::expand() {
    T* new_block = new T[m_block_size];
    m_blocks.push_back(new_block);

    // Add to free list
    for (size_t i = 0; i < m_block_size; ++i) {
        Block* block = reinterpret_cast<Block*>(&new_block[i]);
        block->data = &new_block[i];
        block->next = m_free_list;
        m_free_list = block;
    }
}

} // namespace utils
} // namespace turbo_snail