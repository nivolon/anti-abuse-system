FROM ubuntu:22.04 as builder

# Install build dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

# Copy source files
COPY CMakeLists.txt .
COPY include/ include/
COPY src/ src/
COPY example-configs/ example-configs/

# Build udpe-builder
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
RUN cmake --build build --parallel

# Generate ETL project
RUN mkdir -p /app/output
RUN ./build/udpe-builder -c example-configs/mt4-to-questdb-corrected.yaml -o /app/output

# Export generated files
FROM scratch as export
COPY --from=builder /app/output /output