# Multi-stage build for C++ point cloud processing module
FROM ubuntu:22.04 AS builder

# Install build dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    libomp-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build

# Copy source
COPY . .

# Build library
RUN mkdir -p build && cd build && \
    cmake .. \
        -DCMAKE_BUILD_TYPE=Release \
        -DBUILD_TESTS=ON \
        -DUSE_OPENMP=ON && \
    cmake --build . --parallel $(nproc)

# Run tests
RUN cd build && ctest --output-on-failure || true

# Final stage – copy built artifacts to /app/lib (mounted as cpp_lib volume)
FROM ubuntu:22.04

RUN apt-get update && apt-get install -y \
    libomp5 \
    && rm -rf /var/lib/apt/lists/*

# Copy compiled library and headers
COPY --from=builder /build/build/libpointcloud.so /output/libpointcloud.so
COPY --from=builder /build/include/ /output/include/

# On startup, copy the .so to the shared volume mount point
# This ensures the API container can find it at /app/lib/libpointcloud.so
CMD ["sh", "-c", "cp /output/libpointcloud.so /app/lib/ && echo 'C++ module: libpointcloud.so copied to /app/lib/'"]
