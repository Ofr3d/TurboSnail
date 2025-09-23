/**
 * @file simd_memory_alignment_impl.hpp
 * @brief Template implementations for SIMD memory alignment utilities
 */

#pragma once

#include "simd_memory_alignment.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace turbo_snail {
namespace simd {

// SIMDVector operations
template<typename T, size_t Size>
void SIMDVector<T, Size>::add(const SIMDVector& other) {
    for (size_t i = 0; i < Size; ++i) {
        data_[i] += other.data_[i];
    }
}

template<typename T, size_t Size>
void SIMDVector<T, Size>::subtract(const SIMDVector& other) {
    for (size_t i = 0; i < Size; ++i) {
        data_[i] -= other.data_[i];
    }
}

template<typename T, size_t Size>
void SIMDVector<T, Size>::multiply(const SIMDVector& other) {
    for (size_t i = 0; i < Size; ++i) {
        data_[i] *= other.data_[i];
    }
}

template<typename T, size_t Size>
void SIMDVector<T, Size>::divide(const SIMDVector& other) {
    for (size_t i = 0; i < Size; ++i) {
        data_[i] /= other.data_[i];
    }
}

template<typename T, size_t Size>
T SIMDVector<T, Size>::dot_product(const SIMDVector& other) const {
    T result = 0;
    for (size_t i = 0; i < Size; ++i) {
        result += data_[i] * other.data_[i];
    }
    return result;
}

// SIMDPoint3D operations
SIMDPoint3D SIMDPoint3D::operator+(const SIMDPoint3D& other) const {
    SIMDPoint3D result;
    result.x = x + other.x;
    result.y = y + other.y;
    result.z = z + other.z;
    return result;
}

SIMDPoint3D SIMDPoint3D::operator-(const SIMDPoint3D& other) const {
    SIMDPoint3D result;
    result.x = x - other.x;
    result.y = y - other.y;
    result.z = z - other.z;
    return result;
}

SIMDPoint3D SIMDPoint3D::operator*(float scalar) const {
    SIMDPoint3D result;
    result.x = x * scalar;
    result.y = y * scalar;
    result.z = z * scalar;
    return result;
}

float SIMDPoint3D::distance_squared(const SIMDPoint3D& other) const {
    float dx = x - other.x;
    float dy = y - other.y;
    float dz = z - other.z;
    return dx * dx + dy * dy + dz * dz;
}

float SIMDPoint3D::length() const {
    return std::sqrt(x * x + y * y + z * z);
}

SIMDPoint3D SIMDPoint3D::normalized() const {
    float len = length();
    if (len < 1e-6f) return SIMDPoint3D(0, 0, 0);
    return SIMDPoint3D(x / len, y / len, z / len);
}

float SIMDPoint3D::dot(const SIMDPoint3D& other) const {
    return x * other.x + y * other.y + z * other.z;
}

SIMDPoint3D SIMDPoint3D::cross(const SIMDPoint3D& other) const {
    return SIMDPoint3D(
        y * other.z - z * other.y,
        z * other.x - x * other.z,
        x * other.y - y * other.x
    );
}

SIMDPoint3D SIMDPoint3D::load_aligned(const float* ptr) {
    SIMDPoint3D result;
    result.x = ptr[0];
    result.y = ptr[1];
    result.z = ptr[2];
    result.w = ptr[3]; // For SIMD alignment
    return result;
}

void SIMDPoint3D::store_aligned(float* ptr) const {
    ptr[0] = x;
    ptr[1] = y;
    ptr[2] = z;
    ptr[3] = w; // For SIMD alignment
}

// SIMDTriangle implementation
SIMDTriangle::SIMDTriangle(const SIMDPoint3D& v0, const SIMDPoint3D& v1, const SIMDPoint3D& v2) {
    vertices[0] = v0;
    vertices[1] = v1;
    vertices[2] = v2;
    calculate_normal();
}

void SIMDTriangle::calculate_normal() {
    SIMDVector3D edge1 = vertices[1] - vertices[0];
    SIMDVector3D edge2 = vertices[2] - vertices[0];
    normal = edge1.cross(edge2).normalized();
}

float SIMDTriangle::area() const {
    SIMDVector3D edge1 = vertices[1] - vertices[0];
    SIMDVector3D edge2 = vertices[2] - vertices[0];
    SIMDVector3D cross = edge1.cross(edge2);
    return cross.length() * 0.5f;
}

SIMDPoint3D SIMDTriangle::centroid() const {
    return SIMDPoint3D(
        (vertices[0].x + vertices[1].x + vertices[2].x) / 3.0f,
        (vertices[0].y + vertices[1].y + vertices[2].y) / 3.0f,
        (vertices[0].z + vertices[1].z + vertices[2].z) / 3.0f
    );
}

bool SIMDTriangle::ray_intersect(const SIMDPoint3D& origin, const SIMDVector3D& direction, float& t) const {
    // Möller–Trumbore intersection algorithm
    SIMDVector3D edge1 = vertices[1] - vertices[0];
    SIMDVector3D edge2 = vertices[2] - vertices[0];

    SIMDVector3D h = direction.cross(edge2);
    float a = edge1.dot(h);

    if (std::abs(a) < 1e-6f) return false; // Ray is parallel to triangle

    float f = 1.0f / a;
    SIMDVector3D s = origin - vertices[0];
    float u = f * s.dot(h);

    if (u < 0.0f || u > 1.0f) return false;

    SIMDVector3D q = s.cross(edge1);
    float v = f * direction.dot(q);

    if (v < 0.0f || u + v > 1.0f) return false;

    t = f * edge2.dot(q);
    return t > 1e-6f;
}

// SIMDMemoryBuffer implementation
template<typename T, size_t Alignment>
SIMDMemoryBuffer<T, Alignment>::SIMDMemoryBuffer(size_t capacity) {
    reserve(capacity);
}

template<typename T, size_t Alignment>
void SIMDMemoryBuffer<T, Alignment>::resize(size_t new_size) {
    buffer_.resize(new_size);
}

template<typename T, size_t Alignment>
void SIMDMemoryBuffer<T, Alignment>::reserve(size_t new_capacity) {
    buffer_.reserve(new_capacity);
}

template<typename T, size_t Alignment>
void SIMDMemoryBuffer<T, Alignment>::fill(T value) {
    std::fill(buffer_.begin(), buffer_.end(), value);
}

template<typename T, size_t Alignment>
void SIMDMemoryBuffer<T, Alignment>::add(const SIMDMemoryBuffer& other) {
    if (buffer_.size() != other.buffer_.size()) {
        throw std::invalid_argument("Buffer sizes must match for addition");
    }

    for (size_t i = 0; i < buffer_.size(); ++i) {
        buffer_[i] += other.buffer_[i];
    }
}

template<typename T, size_t Alignment>
void SIMDMemoryBuffer<T, Alignment>::multiply(T scalar) {
    for (auto& element : buffer_) {
        element *= scalar;
    }
}

template<typename T, size_t Alignment>
T SIMDMemoryBuffer<T, Alignment>::sum() const {
    T result = 0;
    for (const auto& element : buffer_) {
        result += element;
    }
    return result;
}

template<typename T, size_t Alignment>
T SIMDMemoryBuffer<T, Alignment>::dot_product(const SIMDMemoryBuffer& other) const {
    if (buffer_.size() != other.buffer_.size()) {
        throw std::invalid_argument("Buffer sizes must match for dot product");
    }

    T result = 0;
    for (size_t i = 0; i < buffer_.size(); ++i) {
        result += buffer_[i] * other.buffer_[i];
    }
    return result;
}

// SIMDMemoryPool implementation
template<typename T, size_t Alignment>
SIMDMemoryPool<T, Alignment>::SIMDMemoryPool(size_t initial_capacity)
    : total_objects_(0), active_objects_(0) {
    allocate_block(initial_capacity);
}

template<typename T, size_t Alignment>
SIMDMemoryPool<T, Alignment>::~SIMDMemoryPool() {
    clear();
}

template<typename T, size_t Alignment>
T* SIMDMemoryPool<T, Alignment>::allocate() {
    if (!free_list_.empty()) {
        T* obj = free_list_.back();
        free_list_.pop_back();
        active_objects_++;
        return obj;
    }

    if (current_block_->used >= current_block_->capacity) {
        allocate_block(current_block_->capacity * 2);
    }

    T* obj = new (&current_block_->data[current_block_->used++]) T();
    total_objects_++;
    active_objects_++;
    return obj;
}

template<typename T, size_t Alignment>
template<typename... Args>
T* SIMDMemoryPool<T, Alignment>::allocate(Args&&... args) {
    if (!free_list_.empty()) {
        T* obj = free_list_.back();
        free_list_.pop_back();
        new (obj) T(std::forward<Args>(args)...);
        active_objects_++;
        return obj;
    }

    if (current_block_->used >= current_block_->capacity) {
        allocate_block(current_block_->capacity * 2);
    }

    T* obj = new (&current_block_->data[current_block_->used++]) T(std::forward<Args>(args)...);
    total_objects_++;
    active_objects_++;
    return obj;
}

template<typename T, size_t Alignment>
T* SIMDMemoryPool<T, Alignment>::allocate_array(size_t count) {
    size_t aligned_count = memory::AlignmentUtils::align_size(count, Alignment / sizeof(T));
    void* memory = _aligned_malloc(aligned_count * sizeof(T), Alignment);

    if (!memory) {
        throw std::bad_alloc();
    }

    total_objects_ += aligned_count;
    active_objects_ += aligned_count;

    return static_cast<T*>(memory);
}

template<typename T, size_t Alignment>
void SIMDMemoryPool<T, Alignment>::deallocate(T* obj) {
    if (!obj) return;

    obj->~T();
    free_list_.push_back(obj);
    active_objects_--;
}

template<typename T, size_t Alignment>
void SIMDMemoryPool<T, Alignment>::deallocate_array(T* array, size_t count) {
    if (!array || count == 0) return;

    _aligned_free(array);
    active_objects_ -= count;
}

template<typename T, size_t Alignment>
void SIMDMemoryPool<T, Alignment>::clear() {
    for (auto* block : blocks_) {
        for (size_t i = 0; i < block->used; ++i) {
            block->data[i].~T();
        }
        _aligned_free(block->data);
        delete block;
    }

    blocks_.clear();
    free_list_.clear();
    current_block_ = nullptr;
    total_objects_ = 0;
    active_objects_ = 0;
}

template<typename T, size_t Alignment>
typename SIMDMemoryPool<T, Alignment>::PoolStats SIMDMemoryPool<T, Alignment>::get_stats() const {
    size_t total_memory = 0;
    for (const auto* block : blocks_) {
        total_memory += block->capacity * sizeof(T);
    }

    double fragmentation_ratio = 0.0;
    if (total_objects_ > 0) {
        fragmentation_ratio = static_cast<double>(free_list_.size()) / total_objects_;
    }

    return PoolStats{
        total_objects_,
        active_objects_,
        total_memory,
        fragmentation_ratio
    };
}

template<typename T, size_t Alignment>
void SIMDMemoryPool<T, Alignment>::allocate_block(size_t size) {
    void* memory = _aligned_malloc(size * sizeof(T), Alignment);
    if (!memory) {
        throw std::bad_alloc();
    }

    Block* block = new Block();
    block->data = static_cast<T*>(memory);
    block->capacity = size;
    block->used = 0;
    block->next = nullptr;

    blocks_.push_back(block);
    current_block_ = block;
}

template<typename T, size_t Alignment>
void SIMDMemoryPool<T, Alignment>::free_block(Block* block) {
    if (block) {
        _aligned_free(block->data);
        delete block;
    }
}

// SIMDMemoryLayout implementation
template<typename T>
void SIMDMemoryLayout::aos_to_soa(const T* aos_data, size_t count,
                                 T* x_array, T* y_array, T* z_array) {
    for (size_t i = 0; i < count; ++i) {
        x_array[i] = aos_data[i * 3 + 0];
        y_array[i] = aos_data[i * 3 + 1];
        z_array[i] = aos_data[i * 3 + 2];
    }
}

template<typename T>
void SIMDMemoryLayout::soa_to_aos(const T* x_array, const T* y_array, const T* z_array,
                                 size_t count, T* aos_data) {
    for (size_t i = 0; i < count; ++i) {
        aos_data[i * 3 + 0] = x_array[i];
        aos_data[i * 3 + 1] = y_array[i];
        aos_data[i * 3 + 2] = z_array[i];
    }
}

template<typename T>
void SIMDMemoryLayout::optimize_cache_layout(T* data, size_t count, size_t element_size) {
    // Simple cache optimization - sort by access patterns
    // This is a simplified implementation
    std::sort(data, data + count, [element_size](const T& a, const T& b) {
        // Sort by memory address for better spatial locality
        return reinterpret_cast<const char*>(&a) < reinterpret_cast<const char*>(&b);
    });
}

template<typename T>
size_t SIMDMemoryLayout::pad_for_simd(size_t count) {
    size_t simd_width = AVX_ALIGNMENT / sizeof(T);
    return (count + simd_width - 1) & ~(simd_width - 1);
}

// SIMDPrefetch implementation
void SIMDPrefetch::prefetch_triangles(const SIMDTriangle* triangles, size_t count) {
    for (size_t i = 0; i < count; i += 4) { // Prefetch in cache line chunks
        prefetch_l1(&triangles[i]);
    }
}

void SIMDPrefetch::prefetch_points(const SIMDPoint3D* points, size_t count) {
    for (size_t i = 0; i < count; i += 4) {
        prefetch_l1(&points[i]);
    }
}

void SIMDPrefetch::prefetch_vectors(const SIMDVector3D* vectors, size_t count) {
    for (size_t i = 0; i < count; i += 4) {
        prefetch_l1(&vectors[i]);
    }
}

// SIMDMatrixOps implementation
void SIMDMatrixOps::multiply_3x3_matrix_vector(const float* matrix, const float* vector, float* result) {
    result[0] = matrix[0] * vector[0] + matrix[1] * vector[1] + matrix[2] * vector[2];
    result[1] = matrix[3] * vector[0] + matrix[4] * vector[1] + matrix[5] * vector[2];
    result[2] = matrix[6] * vector[0] + matrix[7] * vector[1] + matrix[8] * vector[2];
}

void SIMDMatrixOps::transpose_3x3_matrix(const float* matrix, float* result) {
    result[0] = matrix[0]; result[1] = matrix[3]; result[2] = matrix[6];
    result[3] = matrix[1]; result[4] = matrix[4]; result[5] = matrix[7];
    result[6] = matrix[2]; result[7] = matrix[5]; result[8] = matrix[8];
}

void SIMDMatrixOps::invert_3x3_matrix(const float* matrix, float* result) {
    // Calculate determinant
    float det = matrix[0] * (matrix[4] * matrix[8] - matrix[5] * matrix[7])
               - matrix[1] * (matrix[3] * matrix[8] - matrix[5] * matrix[6])
               + matrix[2] * (matrix[3] * matrix[7] - matrix[4] * matrix[6]);

    if (std::abs(det) < 1e-6f) {
        // Matrix is singular, set to identity
        std::memset(result, 0, 9 * sizeof(float));
        result[0] = result[4] = result[8] = 1.0f;
        return;
    }

    float inv_det = 1.0f / det;

    // Calculate inverse using adjugate matrix
    result[0] = (matrix[4] * matrix[8] - matrix[5] * matrix[7]) * inv_det;
    result[1] = (matrix[2] * matrix[7] - matrix[1] * matrix[8]) * inv_det;
    result[2] = (matrix[1] * matrix[5] - matrix[2] * matrix[4]) * inv_det;
    result[3] = (matrix[5] * matrix[6] - matrix[3] * matrix[8]) * inv_det;
    result[4] = (matrix[0] * matrix[8] - matrix[2] * matrix[6]) * inv_det;
    result[5] = (matrix[3] * matrix[2] - matrix[0] * matrix[5]) * inv_det;
    result[6] = (matrix[3] * matrix[7] - matrix[4] * matrix[6]) * inv_det;
    result[7] = (matrix[1] * matrix[6] - matrix[0] * matrix[7]) * inv_det;
    result[8] = (matrix[0] * matrix[4] - matrix[1] * matrix[3]) * inv_det;
}

void SIMDMatrixOps::multiply_4x4_matrix_vector(const float* matrix, const float* vector, float* result) {
    result[0] = matrix[0] * vector[0] + matrix[1] * vector[1] + matrix[2] * vector[2] + matrix[3] * vector[3];
    result[1] = matrix[4] * vector[0] + matrix[5] * vector[1] + matrix[6] * vector[2] + matrix[7] * vector[3];
    result[2] = matrix[8] * vector[0] + matrix[9] * vector[1] + matrix[10] * vector[2] + matrix[11] * vector[3];
    result[3] = matrix[12] * vector[0] + matrix[13] * vector[1] + matrix[14] * vector[2] + matrix[15] * vector[3];
}

void SIMDMatrixOps::multiply_4x4_matrices(const float* a, const float* b, float* result) {
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            result[i * 4 + j] = 0;
            for (int k = 0; k < 4; ++k) {
                result[i * 4 + j] += a[i * 4 + k] * b[k * 4 + j];
            }
        }
    }
}

void SIMDMatrixOps::transform_points(const float* matrix, const float* points, float* result, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        const float* point = &points[i * 3];
        float* res_point = &result[i * 3];

        // Use 4x4 matrix with homogeneous coordinates
        float homogeneous_point[4] = {point[0], point[1], point[2], 1.0f};
        float homogeneous_result[4];

        multiply_4x4_matrix_vector(matrix, homogeneous_point, homogeneous_result);

        // Convert back to 3D
        res_point[0] = homogeneous_result[0];
        res_point[1] = homogeneous_result[1];
        res_point[2] = homogeneous_result[2];
    }
}

void SIMDMatrixOps::transform_normals(const float* matrix, const float* normals, float* result, size_t count) {
    // For normals, we need to use the inverse transpose of the matrix
    float inv_matrix[16];

    // Extract 3x3 rotation part and invert it
    float rot_matrix[9] = {
        matrix[0], matrix[1], matrix[2],
        matrix[4], matrix[5], matrix[6],
        matrix[8], matrix[9], matrix[10]
    };

    float inv_rot_matrix[9];
    invert_3x3_matrix(rot_matrix, inv_rot_matrix);

    for (size_t i = 0; i < count; ++i) {
        const float* normal = &normals[i * 3];
        float* res_normal = &result[i * 3];

        multiply_3x3_matrix_vector(inv_rot_matrix, normal, res_normal);
    }
}

// SIMD capabilities detection
SIMDCapabilities get_simd_capabilities() {
    SIMDCapabilities caps{};

    // Check CPUID for SIMD instruction support
    int cpu_info[4];

    // Check for SSE2
    __cpuid(cpu_info, 1);
    caps.sse2_supported = (cpu_info[3] & (1 << 26)) != 0;
    caps.sse3_supported = (cpu_info[2] & (1 << 0)) != 0;
    caps.ssse3_supported = (cpu_info[2] & (1 << 9)) != 0;
    caps.sse41_supported = (cpu_info[2] & (1 << 19)) != 0;
    caps.sse42_supported = (cpu_info[2] & (1 << 20)) != 0;

    // Check for AVX
    caps.avx_supported = (cpu_info[2] & (1 << 28)) != 0;

    // Check for AVX2 and AVX512
    __cpuid_count(cpu_info, 7, 0);
    caps.avx2_supported = (cpu_info[1] & (1 << 5)) != 0;
    caps.avx512f_supported = (cpu_info[1] & (1 << 16)) != 0;
    caps.avx512cd_supported = (cpu_info[1] & (1 << 28)) != 0;
    caps.avx512dq_supported = (cpu_info[1] & (1 << 17)) != 0;
    caps.avx512bw_supported = (cpu_info[1] & (1 << 30)) != 0;
    caps.avx512vl_supported = (cpu_info[1] & (1 << 31)) != 0;

    // Determine best available instruction set
    if (caps.avx512f_supported) {
        caps.instruction_set = "AVX-512";
        caps.preferred_alignment = AVX512_ALIGNMENT;
        caps.vector_size = 64;
    } else if (caps.avx2_supported) {
        caps.instruction_set = "AVX2";
        caps.preferred_alignment = AVX_ALIGNMENT;
        caps.vector_size = 32;
    } else if (caps.avx_supported) {
        caps.instruction_set = "AVX";
        caps.preferred_alignment = AVX_ALIGNMENT;
        caps.vector_size = 32;
    } else if (caps.sse42_supported) {
        caps.instruction_set = "SSE4.2";
        caps.preferred_alignment = SSE_ALIGNMENT;
        caps.vector_size = 16;
    } else if (caps.sse2_supported) {
        caps.instruction_set = "SSE2";
        caps.preferred_alignment = SSE_ALIGNMENT;
        caps.vector_size = 16;
    } else {
        caps.instruction_set = "None";
        caps.preferred_alignment = 16;
        caps.vector_size = 16;
    }

    return caps;
}

} // namespace simd
} // namespace turbo_snail