#pragma once

#include "config_parser.hpp"
#include <string>

namespace udpe::builder {

class MainGenerator {
public:
    MainGenerator() = default;
    
    std::string generateMain(const ETLProcessConfig& config);
    
private:
    std::string generateIncludes(const ETLProcessConfig& config);
    std::string generateConfigStructs(const ETLProcessConfig& config);
    std::string generatePipelineSetup(const ETLProcessConfig& config);
    std::string generateConfigInitialization(const ETLProcessConfig& config);
    std::string toCamelCase(const std::string& str);
};

} // namespace udpe::builder