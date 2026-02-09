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
RUN cd build && ctest --output-on-failure

# Final stage - just the built library
FROM ubuntu:22.04

RUN apt-get update && apt-get install -y \
    libomp5 \
    && rm -rf /var/lib/apt/lists/*

COPY --from=builder /build/build/libpointcloud.so /app/lib/
COPY --from=builder /build/include/ /app/include/

# Signal successful build
CMD ["echo", "C++ module built successfully"]
