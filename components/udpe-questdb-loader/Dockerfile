FROM ubuntu:22.04

# Install build and test dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    libgtest-dev \
    && rm -rf /var/lib/apt/lists/*

# Build GoogleTest
RUN cd /usr/src/gtest && \
    cmake . -DBUILD_SHARED_LIBS=ON && \
    make && \
    cp lib/*.so /usr/lib/

# Set C++20 as default
ENV CXX=g++
ENV CC=gcc
ENV CMAKE_CXX_STANDARD=20

# Create workspace
WORKDIR /workspace

# Copy source code
COPY . .

# Copy and build udpe-core dependency
COPY ../udpe-core /tmp/udpe-core
RUN cd /tmp/udpe-core && \
    cmake -S . -B build -DBUILD_TESTING=OFF -DCMAKE_BUILD_TYPE=Release && \
    cmake --build build --parallel && \
    cmake --install build

# Build and test questdb-loader
RUN cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug && \
    cmake --build build --parallel && \
    cmake --build build --target test

# Default command (tests already passed during build)
CMD ["/bin/bash"]