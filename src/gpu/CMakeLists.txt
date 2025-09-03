# GPU Acceleration Module
# Supports CUDA when available, falls back to CPU otherwise

# Check if CUDA is available
find_package(CUDA QUIET)

if(CUDA_FOUND)
    enable_language(CUDA)
    message(STATUS "🔥 CUDA found - enabling GPU acceleration")
    
    # CUDA-specific settings
    set(CUDA_NVCC_FLAGS ${CUDA_NVCC_FLAGS} -std=c++14 -O3)
    
    # Create CUDA library
    cuda_add_library(mako_gpu
        cuda_slicer.cpp
        cuda_kernels.cu
    )
    
    target_compile_definitions(mako_gpu PRIVATE CUDA_AVAILABLE)
    target_link_libraries(mako_gpu ${CUDA_LIBRARIES})
    
else()
    message(STATUS "⚠️  CUDA not found - GPU acceleration will use CPU fallback")
    
    # CPU-only version
    add_library(mako_gpu
        cuda_slicer.cpp
    )
    
    # No CUDA_AVAILABLE definition - will use CPU fallback paths
endif()

# Common includes and linking
target_include_directories(mako_gpu PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(mako_gpu mako_core)