#pragma once

#include "config_parser.hpp"
#include <string>

namespace udpe::builder {

class DockerGenerator {
public:
    DockerGenerator() = default;
    
    std::string generateDockerfile(const ETLProcessConfig& config);
    std::string generateDockerCompose(const ETLProcessConfig& config);
    
private:
    std::string generateBuildStage(const ETLProcessConfig& config);
    std::string generateRuntimeStage(const ETLProcessConfig& config);
};

} // namespace udpe::builder