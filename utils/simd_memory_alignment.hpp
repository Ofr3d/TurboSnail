/**
 * @file simd_memory_alignment.hpp
 * @brief Advanced memory alignment utilities for SIMD operations
 *
 * This file provides comprehensive memory alignment utilities specifically designed
 * for SIMD operations in 3D slicing and geometric computations.
 */

#pragma once

#include "advanced_memory_allocator.hpp"
#include <immintrin.h>
#include <array>
#include <memory>
#include <type_traits>

namespace turbo_snail {
namespace simd {

// SIMD instruction set detection and capabilities
struct SIMDCapabilities {
    bool sse2_supported;
    bool sse3_supported;
    bool ssse3_supported;
    bool sse41_supported;
    bool sse42_supported;
    bool avx_supported;
    bool avx2_supported;
    bool avx512f_supported;
    bool avx512cd_supported;
    bool avx512dq_supported;
    bool avx512bw_supported;
    bool avx512vl_supported;
    size_t preferred_alignment;
    size_t vector_size;
    std::string instruction_set;
};

/**
 * @brief Get SIMD capabilities of current CPU
 */
SIMDCapabilities get_simd_capabilities();

// Alignment constants for different SIMD instruction sets
constexpr size_t SSE_ALIGNMENT = 16;     // 128-bit vectors
constexpr size_t AVX_ALIGNMENT = 32;     // 256-bit vectors
constexpr size_t AVX512_ALIGNMENT = 64;  // 512-bit vectors
constexpr size_t CACHE_LINE_ALIGNMENT = 64;

/**
 * @brief SIMD-aligned memory allocator
 */
template<typename T, size_t Alignment = AVX_ALIGNMENT>
class SIMDAlignedAllocator {
public:
    static_assert(Alignment >= 16 && (Alignment & (Alignment - 1)) == 0,
                 "Alignment must be a power of 2 and at least 16 bytes");

    using value_type = T;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;

    template<typename U>
    struct rebind {
        using other = SIMDAlignedAllocator<U, Alignment>;
    };

    SIMDAlignedAllocator() noexcept = default;

    template<typename U>
    SIMDAlignedAllocator(const SIMDAlignedAllocator<U, Alignment>&) noexcept {}

    pointer allocate(size_type n) {
        if (n == 0) return nullptr;

        size_type bytes_needed = n * sizeof(T);
        void* ptr = _aligned_malloc(bytes_needed, Alignment);

        if (!ptr) {
            throw std::bad_alloc();
        }

        // Zero-initialize for better SIMD performance
        std::memset(ptr, 0, bytes_needed);

        // Track allocation if memory tracker is enabled
        if (memory::MemoryTracker::instance().is_enabled()) {
            memory::MemoryTracker::instance().track_allocation(ptr, bytes_needed, "simd_allocator");
        }

        return static_cast<pointer>(ptr);
    }

    void deallocate(pointer p, size_type n) {
        if (p) {
            size_type bytes_freed = n * sizeof(T);

            // Track deallocation if memory tracker is enabled
            if (memory::MemoryTracker::instance().is_enabled()) {
                memory::MemoryTracker::instance().track_deallocation(p, bytes_freed);
            }

            _aligned_free(p);
        }
    }

    template<typename U, typename... Args>
    void construct(U* p, Args&&... args) {
        new (p) U(std::forward<Args>(args)...);
    }

    template<typename U>
    void destroy(U* p) {
        p->~U();
    }

    // Get alignment
    static constexpr size_type get_alignment() { return Alignment; }
};

template<typename T, typename U, size_t A>
bool operator==(const SIMDAlignedAllocator<T, A>&, const SIMDAlignedAllocator<U, A>&) {
    return true;
}

template<typename T, typename U, size_t A>
bool operator!=(const SIMDAlignedAllocator<T, A>&, const SIMDAlignedAllocator<U, A>&) {
    return false;
}

/**
 * @brief SIMD vector wrapper with aligned storage
 */
template<typename T, size_t Size>
class alignas(AVX_ALIGNMENT) SIMDVector {
public:
    static_assert(Size > 0, "Vector size must be positive");
    static_assert((Size * sizeof(T)) % 16 == 0, "Vector size must be SIMD-compatible");

    using value_type = T;
    using iterator = T*;
    using const_iterator = const T*;

    SIMDVector() = default;

    // Constructor from scalar value
    explicit SIMDVector(T value) {
        fill(value);
    }

    // Constructor from array
    SIMDVector(const T (&data)[Size]) {
        std::copy(std::begin(data), std::end(data), data_);
    }

    // Element access
    T& operator[](size_t index) { return data_[index]; }
    const T& operator[](size_t index) const { return data_[index]; }

    T& at(size_t index) {
        if (index >= Size) throw std::out_of_range("SIMDVector index out of range");
        return data_[index];
    }

    const T& at(size_t index) const {
        if (index >= Size) throw std::out_of_range("SIMDVector index out of range");
        return data_[index];
    }

    // Fill with scalar value
    void fill(T value) {
        for (size_t i = 0; i < Size; ++i) {
            data_[i] = value;
        }
    }

    // Iterator access
    iterator begin() { return data_; }
    iterator end() { return data_ + Size; }
    const_iterator begin() const { return data_; }
    const_iterator end() const { return data_ + Size; }
    const_iterator cbegin() const { return data_; }
    const_iterator cend() const { return data_ + Size; }

    // Data access
    T* data() { return data_; }
    const T* data() const { return data_; }

    // Size information
    static constexpr size_t size() { return Size; }
    static constexpr size_t byte_size() { return Size * sizeof(T); }

    // SIMD operations (will be specialized for different types)
    void add(const SIMDVector& other);
    void subtract(const SIMDVector& other);
    void multiply(const SIMDVector& other);
    void divide(const SIMDVector& other);
    T dot_product(const SIMDVector& other) const;

private:
    alignas(AVX_ALIGNMENT) T data_[Size];
};

/**
 * @brief SIMD-optimized geometric structures
 */
struct alignas(AVX_ALIGNMENT) SIMDPoint3D {
    alignas(AVX_ALIGNMENT) float x, y, z, w; // w for SIMD alignment

    SIMDPoint3D() : x(0), y(0), z(0), w(0) {}
    SIMDPoint3D(float x_, float y_, float z_) : x(x_), y(y_), z(z_), w(0) {}

    // SIMD-optimized operations
    SIMDPoint3D operator+(const SIMDPoint3D& other) const;
    SIMDPoint3D operator-(const SIMDPoint3D& other) const;
    SIMDPoint3D operator*(float scalar) const;
    float distance_squared(const SIMDPoint3D& other) const;
    float length() const;
    SIMDPoint3D normalized() const;
    float dot(const SIMDPoint3D& other) const;
    SIMDPoint3D cross(const SIMDPoint3D& other) const;

    // Load/store operations
    static SIMDPoint3D load_aligned(const float* ptr);
    void store_aligned(float* ptr) const;
};

struct alignas(AVX_ALIGNMENT) SIMDVector3D {
    alignas(AVX_ALIGNMENT) float x, y, z, w; // w for SIMD alignment

    SIMDVector3D() : x(0), y(0), z(0), w(0) {}
    SIMDVector3D(float x_, float y_, float z_) : x(x_), y(y_), z(z_), w(0) {}

    // Convert to/from regular Point3D
    explicit operator geometry::Point3D() const {
        return geometry::Point3D(x, y, z);
    }

    static SIMDVector3D from_point(const geometry::Point3D& point) {
        return SIMDVector3D(static_cast<float>(point.x),
                          static_cast<float>(point.y),
                          static_cast<float>(point.z));
    }
};

/**
 * @brief SIMD-optimized triangle structure
 */
struct alignas(AVX_ALIGNMENT) SIMDTriangle {
    SIMDPoint3D vertices[3];
    SIMDVector3D normal;

    SIMDTriangle() = default;
    SIMDTriangle(const SIMDPoint3D& v0, const SIMDPoint3D& v1, const SIMDPoint3D& v2);

    void calculate_normal();
    float area() const;
    SIMDPoint3D centroid() const;
    bool ray_intersect(const SIMDPoint3D& origin, const SIMDVector3D& direction, float& t) const;
};

/**
 * @brief SIMD memory buffer for efficient batch operations
 */
template<typename T, size_t Alignment = AVX_ALIGNMENT>
class SIMDMemoryBuffer {
public:
    using Allocator = SIMDAlignedAllocator<T, Alignment>;
    using Vector = std::vector<T, Allocator>;

    SIMDMemoryBuffer() = default;
    explicit SIMDMemoryBuffer(size_t capacity);

    // Resize buffer
    void resize(size_t new_size);
    void reserve(size_t new_capacity);

    // Access data
    T* data() { return buffer_.data(); }
    const T* data() const { return buffer_.data(); }
    size_t size() const { return buffer_.size(); }
    size_t capacity() const { return buffer_.capacity(); }

    // SIMD-optimized operations
    void fill(T value);
    void add(const SIMDMemoryBuffer& other);
    void multiply(T scalar);
    T sum() const;
    T dot_product(const SIMDMemoryBuffer& other) const;

    // Iterator access
    typename Vector::iterator begin() { return buffer_.begin(); }
    typename Vector::iterator end() { return buffer_.end(); }
    typename Vector::const_iterator begin() const { return buffer_.begin(); }
    typename Vector::const_iterator end() const { return buffer_.end(); }

    // Element access
    T& operator[](size_t index) { return buffer_[index]; }
    const T& operator[](size_t index) const { return buffer_[index]; }

private:
    Vector buffer_;
};

/**
 * @brief SIMD memory pool for geometric objects
 */
template<typename T, size_t Alignment = AVX_ALIGNMENT>
class SIMDMemoryPool {
public:
    SIMDMemoryPool(size_t initial_capacity = 1024);
    ~SIMDMemoryPool();

    // Allocate object from pool
    T* allocate();
    template<typename... Args>
    T* allocate(Args&&... args);

    // Allocate array from pool
    T* allocate_array(size_t count);

    // Deallocate object
    void deallocate(T* obj);

    // Deallocate array
    void deallocate_array(T* array, size_t count);

    // Clear pool
    void clear();

    // Get statistics
    struct PoolStats {
        size_t total_objects;
        size_t active_objects;
        size_t memory_bytes;
        size_t fragmentation_ratio;
    };

    PoolStats get_stats() const;

private:
    struct Block {
        T* data;
        size_t capacity;
        size_t used;
        Block* next;
    };

    void allocate_block(size_t size);
    void free_block(Block* block);

    Block* current_block_;
    std::vector<Block*> blocks_;
    std::vector<T*> free_list_;
    size_t total_objects_;
    size_t active_objects_;
};

/**
 * @brief SIMD-optimized matrix operations
 */
class SIMDMatrixOps {
public:
    // 3x3 matrix operations
    static void multiply_3x3_matrix_vector(const float* matrix, const float* vector, float* result);
    static void transpose_3x3_matrix(const float* matrix, float* result);
    static void invert_3x3_matrix(const float* matrix, float* result);

    // 4x4 matrix operations (for transformations)
    static void multiply_4x4_matrix_vector(const float* matrix, const float* vector, float* result);
    static void multiply_4x4_matrices(const float* a, const float* b, float* result);

    // Batch operations
    static void transform_points(const float* matrix, const float* points, float* result, size_t count);
    static void transform_normals(const float* matrix, const float* normals, float* result, size_t count);
};

/**
 * @brief Prefetch utilities for cache optimization
 */
class SIMDPrefetch {
public:
    /**
     * @brief Prefetch data into L1 cache
     */
    static void prefetch_l1(const void* ptr) {
        _mm_prefetch(static_cast<const char*>(ptr), _MM_HINT_T0);
    }

    /**
     * @brief Prefetch data into L2 cache
     */
    static void prefetch_l2(const void* ptr) {
        _mm_prefetch(static_cast<const char*>(ptr), _MM_HINT_T1);
    }

    /**
     * @brief Prefetch data into L3 cache
     */
    static void prefetch_l3(const void* ptr) {
        _mm_prefetch(static_cast<const char*>(ptr), _MM_HINT_T2);
    }

    /**
     * @brief Prefetch for temporal locality (data will be reused)
     */
    static void prefetch_temporal(const void* ptr) {
        _mm_prefetch(static_cast<const char*>(ptr), _MM_HINT_T0);
    }

    /**
     * @brief Prefetch for non-temporal locality (data will be used once)
     */
    static void prefetch_non_temporal(const void* ptr) {
        _mm_prefetch(static_cast<const char*>(ptr), _MM_HINT_NTA);
    }

    /**
     * @brief Prefetch array of objects with stride
     */
    template<typename T>
    static void prefetch_array(const T* array, size_t count, size_t stride = 1) {
        for (size_t i = 0; i < count; i += stride) {
            prefetch_l1(&array[i]);
        }
    }

    /**
     * @brief Prefetch geometric objects for slicing operations
     */
    static void prefetch_triangles(const SIMDTriangle* triangles, size_t count);
    static void prefetch_points(const SIMDPoint3D* points, size_t count);
    static void prefetch_vectors(const SIMDVector3D* vectors, size_t count);
};

/**
 * @brief Type aliases for SIMD containers
 */
template<typename T>
using SIMDVector = std::vector<T, SIMDAlignedAllocator<T, AVX_ALIGNMENT>>;

template<typename T>
using SSEVector = std::vector<T, SIMDAlignedAllocator<T, SSE_ALIGNMENT>>;

template<typename T>
using AVX512Vector = std::vector<T, SIMDAlignedAllocator<T, AVX512_ALIGNMENT>>;

using SIMDPointVector = SIMDVector<SIMDPoint3D>;
using SIMDTriangleVector = SIMDVector<SIMDTriangle>;
using SIMDVectorVector = SIMDVector<SIMDVector3D>;

/**
 * @brief Memory layout optimization utilities
 */
class SIMDMemoryLayout {
public:
    /**
     * @brief Structure of Arrays (SoA) layout for better SIMD performance
     */
    template<typename T, size_t Count>
    struct SoA {
        alignas(AVX_ALIGNMENT) std::array<T, Count> x;
        alignas(AVX_ALIGNMENT) std::array<T, Count> y;
        alignas(AVX_ALIGNMENT) std::array<T, Count> z;
        alignas(AVX_ALIGNMENT) std::array<T, Count> w; // For alignment
    };

    /**
     * @brief Convert Array of Structures (AoS) to Structure of Arrays (SoA)
     */
    template<typename T>
    static void aos_to_soa(const T* aos_data, size_t count,
                           T* x_array, T* y_array, T* z_array);

    /**
     * @brief Convert Structure of Arrays (SoA) to Array of Structures (AoS)
     */
    template<typename T>
    static void soa_to_aos(const T* x_array, const T* y_array, const T* z_array,
                           size_t count, T* aos_data);

    /**
     * @brief Optimize memory layout for cache efficiency
     */
    template<typename T>
    static void optimize_cache_layout(T* data, size_t count, size_t element_size);

    /**
     * @brief Pad array for SIMD alignment
     */
    template<typename T>
    static size_t pad_for_simd(size_t count);
};

// Convenience macros
#define SIMD_ALIGNED_NEW(Type, ...) \
    new (turbo_snail::simd::SIMDAlignedAllocator<Type, AVX_ALIGNMENT>().allocate(1)) Type(__VA_ARGS__)

#define SIMD_ALIGNED_DELETE(ptr) \
    do { \
        if (ptr) { \
            ptr->~Type(); \
            turbo_snail::simd::SIMDAlignedAllocator<Type, AVX_ALIGNMENT>().deallocate(ptr, 1); \
        } \
    } while(0)

#define SIMD_ALIGNED_ARRAY(Type, count) \
    turbo_snail::simd::SIMDAlignedAllocator<Type, AVX_ALIGNMENT>().allocate(count)

#define SIMD_PREFETCH_L1(ptr) \
    turbo_snail::simd::SIMDPrefetch::prefetch_l1(ptr)

#define SIMD_PREFETCH_L2(ptr) \
    turbo_snail::simd::SIMDPrefetch::prefetch_l2(ptr)

#define SIMD_PREFETCH_L3(ptr) \
    turbo_snail::simd::SIMDPrefetch::prefetch_l3(ptr)

} // namespace simd
} // namespace turbo_snail

// Template implementations
#include "simd_memory_alignment_impl.hpp"