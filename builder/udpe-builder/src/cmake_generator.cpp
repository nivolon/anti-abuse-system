#include "cmake_generator.hpp"
#include <sstream>
#include <filesystem>

namespace udpe::builder {

std::string CMakeGenerator::generateCMakeLists(const ETLProcessConfig& config) {
    std::ostringstream oss;
    
    oss << "cmake_minimum_required(VERSION 3.20)\n";
    oss << "project(" << config.output_name << " VERSION " << config.version << ")\n\n";
    
    oss << "set(CMAKE_CXX_STANDARD 20)\n";
    oss << "set(CMAKE_CXX_STANDARD_REQUIRED ON)\n";
    oss << "set(CMAKE_CXX_EXTENSIONS OFF)\n\n";
    
    oss << "include(FetchContent)\n\n";
    
    // Generate FetchContent for components
    oss << generateFetchContent(config.extractor);
    for (const auto& transform : config.transforms) {
        oss << generateFetchContent(transform);
    }
    oss << generateFetchContent(config.loader);
    
    oss << "\n# Make all content available\n";
    oss << "FetchContent_MakeAvailable(\n";
    oss << "    " << config.extractor.name << "\n";
    for (const auto& transform : config.transforms) {
        oss << "    " << transform.name << "\n";
    }
    oss << "    " << config.loader.name << "\n";
    oss << ")\n\n";
    
    oss << generateMainExecutable(config);
    
    return oss.str();
}

std::string CMakeGenerator::generateFetchContent(const ComponentConfig& component) {
    std::ostringstream oss;
    
    oss << "# Fetch " << component.name << " component\n";
    oss << "FetchContent_Declare(\n";
    oss << "    " << component.name << "\n";
    
    if (component.source_type == "git") {
        oss << "    GIT_REPOSITORY " << component.source_url << "\n";
        if (!component.source_tag.empty()) {
            oss << "    GIT_TAG " << component.source_tag << "\n";
        }
    } else if (component.source_type == "local") {
        oss << "    SOURCE_DIR " << component.source_path << "\n";
    }
    
    oss << ")\n\n";
    
    return oss.str();
}

std::string CMakeGenerator::generateMainExecutable(const ETLProcessConfig& config) {
    std::ostringstream oss;
    
    oss << "# Create main executable\n";
    oss << "add_executable(" << config.output_name << " main.cpp)\n\n";
    
    oss << "# Link component libraries\n";
    oss << "target_link_libraries(" << config.output_name << "\n";
    oss << "    PRIVATE\n";
    oss << "    " << config.extractor.name << "\n";
    for (const auto& transform : config.transforms) {
        oss << "    " << transform.name << "\n";
    }
    oss << "    " << config.loader.name << "\n";
    oss << ")\n\n";
    
    oss << "# Include directories\n";
    oss << "target_include_directories(" << config.output_name << "\n";
    oss << "    PRIVATE\n";
    oss << "    ${" << config.extractor.name << "_SOURCE_DIR}/include\n";
    for (const auto& transform : config.transforms) {
        oss << "    ${" << transform.name << "_SOURCE_DIR}/include\n";
    }
    oss << "    ${" << config.loader.name << "_SOURCE_DIR}/include\n";
    oss << ")\n";
    
    return oss.str();
}

} // namespace udpe::builder