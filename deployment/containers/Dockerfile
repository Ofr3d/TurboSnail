# TurboSnail 3D Slicer - Docker Container
# Multi-stage build for production deployment

# Stage 1: Build stage
FROM ubuntu:22.04 AS builder

# Install build dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    wget \
    curl \
    unzip \
    pkg-config \
    libx11-dev \
    libgl1-mesa-dev \
    libglu1-mesa-dev \
    libxi-dev \
    libxrandr-dev \
    libxinerama-dev \
    libxcursor-dev \
    libxext-dev \
    libwayland-dev \
    libxkbcommon-dev \
    vulkan-tools \
    libvulkan-dev \
    ocl-icd-opencl-dev \
    && rm -rf /var/lib/apt/lists/*

# Install vcpkg
RUN git clone https://github.com/microsoft/vcpkg.git /opt/vcpkg
RUN cd /opt/vcpkg && ./bootstrap-vcpkg.sh

# Copy source code
WORKDIR /opt/turbosnail
COPY . .

# Build TurboSnail
RUN mkdir build && cd build \
    && cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=/opt/vcpkg/scripts/buildsystems/vcpkg.cmake \
    && make -j$(nproc)

# Stage 2: Runtime stage
FROM ubuntu:22.04

# Install runtime dependencies
RUN apt-get update && apt-get install -y \
    libx11-6 \
    libgl1-mesa-glx \
    libglu1-mesa \
    libxi6 \
    libxrandr2 \
    libxinerama1 \
    libxcursor1 \
    libxext6 \
    libwayland-client0 \
    libxkbcommon0 \
    vulkan-tools \
    ocl-icd-opencl-dev \
    ca-certificates \
    curl \
    wget \
    && rm -rf /var/lib/apt/lists/*

# Create user
RUN groupadd -r turbosnail && useradd -r -g turbosnail turbosnail

# Set up directories
RUN mkdir -p /opt/turbosnail /opt/turbosnail/data /opt/turbosnail/config /opt/turbosnail/logs /opt/turbosnail/cache
RUN chown -R turbosnail:turbosnail /opt/turbosnail

# Copy built files from builder stage
COPY --from=builder /opt/turbosnail/build/bin/turbo_snail /opt/turbosnail/
COPY --from=builder /opt/turbosnail/build/lib/*.so* /opt/turbosnail/lib/
COPY --from=builder /opt/vcpkg/installed/x64-linux/lib/*.so* /opt/turbosnail/lib/

# Copy configuration files
COPY config/ /opt/turbosnail/config/
COPY README.md /opt/turbosnail/
COPY LICENSE /opt/turbosnail/

# Set environment variables
ENV TURBOSNAIL_HOME=/opt/turbosnail
ENV LD_LIBRARY_PATH=/opt/turbosnail/lib:$LD_LIBRARY_PATH
export PATH=/opt/turbosnail:$PATH

# Create symlink for libraries
RUN ldconfig /opt/turbosnail/lib

# Switch to non-root user
USER turbosnail
WORKDIR /opt/turbosnail

# Expose port for web interface (if needed)
EXPOSE 8080

# Health check
HEALTHCHECK --interval=30s --timeout=10s --start-period=5s --retries=3 \
    CMD /opt/turbosnail/turbo_snail --version || exit 1

# Labels
LABEL maintainer="TurboSnail Team <support@turbosnail.com>"
LABEL description="TurboSnail 3D Slicer - Production-grade slicing software"
LABEL version="1.0.0"
LABEL vendor="TurboSnail"

# Default command
CMD ["/opt/turbosnail/turbo_snail", "--help"]