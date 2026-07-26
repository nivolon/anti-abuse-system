#pragma once

#include "config_parser.hpp"
#include <string>
#include <filesystem>

namespace udpe::builder {

class CMakeGenerator {
public:
    CMakeGenerator() = default;
    
    std::string generateCMakeLists(const ETLProcessConfig& config);
    
private:
    std::string generateFetchContent(const ComponentConfig& component);
    std::string generateComponentTarget(const ComponentConfig& component);
    std::string generateMainExecutable(const ETLProcessConfig& config);
};

} // namespace udpe::builder