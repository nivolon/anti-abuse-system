#include "config_parser.hpp"
#include <fstream>
#include <stdexcept>

namespace udpe::builder {

ETLProcessConfig ConfigParser::parseFromFile(const std::string& config_path) {
    std::ifstream file(config_path);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open config file: " + config_path);
    }
    
    YAML::Node root = YAML::LoadFile(config_path);
    return parseFromYAML(root);
}

ETLProcessConfig ConfigParser::parseFromYAML(const YAML::Node& root) {
    ETLProcessConfig config;
    
    config.name = root["name"].as<std::string>();
    config.description = root["description"].as<std::string>(""); 
    config.version = root["version"].as<std::string>("1.0.0");
    
    // Parse extractor
    config.extractor = parseComponent(root["extractor"], "extractor");
    
    // Parse transforms
    if (root["transforms"]) {
        for (const auto& transform_node : root["transforms"]) {
            config.transforms.push_back(parseComponent(transform_node, "transform"));
        }
    }
    
    // Parse loader
    config.loader = parseComponent(root["loader"], "loader");
    
    // Parse build settings
    config.output_name = root["output_name"].as<std::string>();
    config.cmake_options = parseStringList(root["cmake_options"]);
    config.docker_enabled = root["docker_enabled"].as<bool>(false);
    config.docker_base_image = root["docker_base_image"].as<std::string>("ubuntu:22.04");
    
    return config;
}

ComponentConfig ConfigParser::parseComponent(const YAML::Node& node, const std::string& default_name) {
    ComponentConfig component;
    
    component.name = node["name"].as<std::string>(default_name);
    component.component = node["component"].as<std::string>();
    component.source_type = node["source_type"].as<std::string>();
    component.source_url = node["source_url"].as<std::string>("");
    component.source_tag = node["source_tag"].as<std::string>("");
    component.source_path = node["source_path"].as<std::string>("");
    
    if (node["config"]) {
        component.config = node["config"];
    }
    
    return component;
}

std::vector<std::string> ConfigParser::parseStringList(const YAML::Node& node) {
    std::vector<std::string> result;
    
    if (node && node.IsSequence()) {
        for (const auto& item : node) {
            result.push_back(item.as<std::string>());
        }
    }
    
    return result;
}

} // namespace udpe::builder