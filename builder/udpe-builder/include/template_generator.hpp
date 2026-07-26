#pragma once

#include "config_parser.hpp"
#include <string>
#include <vector>
#include <map>
#include <filesystem>

namespace udpe::builder {

struct ComponentMetadata {
    std::string name;
    std::string target_name;
    std::string main_header;
    std::string main_class;
    std::string namespace_name;
    std::string input_type;
    std::string output_type;
    std::vector<std::string> dependencies;
    std::map<std::string, std::string> config_fields;
};

class TemplateGenerator {
public:
    TemplateGenerator() = default;
    
    std::string generateMainCpp(const ETLProcessConfig& config);
    std::string generateCMakeLists(const ETLProcessConfig& config);
    std::string generateDockerfile(const ETLProcessConfig& config);
    std::string generateDockerCompose(const ETLProcessConfig& config);
    
private:
    // Component introspection
    ComponentMetadata inspectComponent(const ComponentSource& source);
    std::string parseComponentHeader(const std::filesystem::path& header_path);
    std::map<std::string, std::string> parseConfigStruct(const std::filesystem::path& header_path);
    std::vector<std::string> parseCMakeDependencies(const std::filesystem::path& cmake_path);
    
    // Generation helpers
    std::string generateIncludes(const std::vector<ComponentMetadata>& components);
    std::string generateConfigStructs(const std::vector<ComponentMetadata>& components);
    std::string generatePipelineTypes(const std::vector<ComponentMetadata>& components);
    std::string generateConfigInitialization(const ETLProcessConfig& config, const std::vector<ComponentMetadata>& components);
    std::string generateDependencyFetching(const ComponentSource& source);
    
    // String utilities
    std::string toUpperCase(const std::string& str);
    std::string toCamelCase(const std::string& str);
    std::string toSnakeCase(const std::string& str);
    std::string replaceAll(std::string str, const std::string& from, const std::string& to);
    std::string replaceVariables(const std::string& str, const std::map<std::string, std::string>& variables);
};

} // namespace udpe::builder