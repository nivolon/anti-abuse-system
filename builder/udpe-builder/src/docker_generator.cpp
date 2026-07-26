#include "docker_generator.hpp"
#include <sstream>

namespace udpe::builder {

std::string DockerGenerator::generateDockerfile(const ETLProcessConfig& config) {
    std::ostringstream oss;
    
    oss << generateBuildStage(config);
    oss << "\n";
    oss << generateRuntimeStage(config);
    
    return oss.str();
}

std::string DockerGenerator::generateBuildStage(const ETLProcessConfig& config) {
    std::ostringstream oss;
    
    oss << "# Build stage\n";
    oss << "FROM ubuntu:22.04 as builder\n\n";
    
    oss << "# Install build dependencies\n";
    oss << "RUN apt-get update && apt-get install -y \\\n";
    oss << "    build-essential \\\n";
    oss << "    cmake \\\n";
    oss << "    git \\\n";
    oss << "    pkg-config \\\n";
    oss << "    libssl-dev \\\n";
    oss << "    && rm -rf /var/lib/apt/lists/*\n\n";
    
    oss << "# Set working directory\n";
    oss << "WORKDIR /app\n\n";
    
    oss << "# Copy generated source files\n";
    oss << "COPY CMakeLists.txt .\n";
    oss << "COPY main.cpp .\n\n";
    
    oss << "# Build the application\n";
    oss << "RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release\n";
    oss << "RUN cmake --build build --parallel\n\n";
    
    return oss.str();
}

std::string DockerGenerator::generateRuntimeStage(const ETLProcessConfig& config) {
    std::ostringstream oss;
    
    oss << "# Runtime stage\n";
    oss << "FROM ubuntu:22.04 as runtime\n\n";
    
    oss << "# Install runtime dependencies\n";
    oss << "RUN apt-get update && apt-get install -y \\\n";
    oss << "    libssl3 \\\n";
    oss << "    ca-certificates \\\n";
    oss << "    && rm -rf /var/lib/apt/lists/*\n\n";
    
    oss << "# Create non-root user\n";
    oss << "RUN useradd -m -u 1000 etl\n";
    oss << "USER etl\n";
    oss << "WORKDIR /app\n\n";
    
    oss << "# Copy built application\n";
    oss << "COPY --from=builder /app/build/" << config.output_name << " ./\n\n";
    
    oss << "# Set executable permissions\n";
    oss << "USER root\n";
    oss << "RUN chmod +x " << config.output_name << "\n";
    oss << "USER etl\n\n";
    
    oss << "# Run the ETL process\n";
    oss << "CMD [\"./" << config.output_name << "\"]\n";
    
    return oss.str();
}

std::string DockerGenerator::generateDockerCompose(const ETLProcessConfig& config) {
    std::ostringstream oss;
    
    oss << "version: '3.8'\n\n";
    oss << "services:\n";
    oss << "  " << config.output_name << ":\n";
    oss << "    build:\n";
    oss << "      context: .\n";
    oss << "      dockerfile: Dockerfile\n";
    oss << "    container_name: " << config.output_name << "\n";
    oss << "    restart: unless-stopped\n";
    
    // Add environment variables if needed
    if (!config.transforms.empty() || !config.extractor.config.IsNull()) {
        oss << "    environment:\n";
        oss << "      - LOG_LEVEL=INFO\n";
    }
    
    // Add volumes for persistent data
    oss << "    volumes:\n";
    oss << "      - ./logs:/app/logs\n";
    oss << "      - ./data:/app/data\n";
    
    // Add networks if needed
    oss << "    networks:\n";
    oss << "      - etl-network\n\n";
    
    oss << "networks:\n";
    oss << "  etl-network:\n";
    oss << "    driver: bridge\n";
    
    return oss.str();
}

} // namespace udpe::builder