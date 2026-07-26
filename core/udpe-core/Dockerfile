FROM ubuntu:22.04

# Install build dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    && rm -rf /var/lib/apt/lists/*

# Set C++20 as default
ENV CXX=g++
ENV CC=gcc
ENV CMAKE_CXX_STANDARD=20

# Create workspace
WORKDIR /workspace

# Copy source code
COPY . .

# Build and install udpe-core
RUN cmake -S . -B build -DBUILD_TESTING=OFF -DCMAKE_BUILD_TYPE=Release && \
    cmake --build build --parallel && \
    cmake --install build

# Default command
CMD ["echo", "udpe-core built and installed successfully"]