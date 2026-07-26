#pragma once

#include <yaml-cpp/yaml.h>
#include <string>
#include <vector>

namespace udpe::builder {

struct ComponentConfig {
    std::string name;
    std::string component;
    std::string source_type; // git, local
    std::string source_url;
    std::string source_tag;
    std::string source_path;
    YAML::Node config;
};

struct ETLProcessConfig {
    std::string name;
    std::string description;
    std::string version;
    
    ComponentConfig extractor;
    std::vector<ComponentConfig> transforms;
    ComponentConfig loader;
    
    std::string output_name;
    std::vector<std::string> cmake_options;
    bool docker_enabled;
    std::string docker_base_image;
};

class ConfigParser {
public:
    static ETLProcessConfig parseFromFile(const std::string& config_path);
    static ETLProcessConfig parseFromYAML(const YAML::Node& root);
    
private:
    static ComponentConfig parseComponent(const YAML::Node& node, const std::string& default_name = "");
    static std::vector<std::string> parseStringList(const YAML::Node& node);
};

} // namespace udpe::builder