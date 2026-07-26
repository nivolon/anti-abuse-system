#include "config_parser.hpp"
#include "cmake_generator.hpp"
#include "main_generator.hpp"
#include "docker_generator.hpp"
#include <cxxopts.hpp>
#include <iostream>
#include <fstream>
#include <filesystem>

using namespace udpe::builder;

int main(int argc, char* argv[]) {
    cxxopts::Options options("udpe-builder", "UDPE ETL Process Builder");
    
    options.add_options()
        ("c,config", "Configuration YAML file", cxxopts::value<std::string>())
        ("o,output", "Output directory", cxxopts::value<std::string>()->default_value("./build"))
        ("h,help", "Print usage");
    
    auto result = options.parse(argc, argv);
    
    if (result.count("help")) {
        std::cout << options.help() << std::endl;
        return 0;
    }
    
    if (!result.count("config")) {
        std::cerr << "Error: Configuration file is required\n";
        std::cout << options.help() << std::endl;
        return 1;
    }
    
    std::string config_path = result["config"].as<std::string>();
    std::string output_dir = result["output"].as<std::string>();
    
    try {
        // Parse configuration
        std::cout << "Parsing configuration: " << config_path << std::endl;
        auto config = ConfigParser::parseFromFile(config_path);
        
        // Create output directory
        std::filesystem::create_directories(output_dir);
        std::filesystem::create_directories(output_dir + "/src");
        
        // Generate code using concept-based generators
        CMakeGenerator cmake_gen;
        MainGenerator main_gen;
        DockerGenerator docker_gen;
        
        // Generate main.cpp
        std::cout << "Generating main.cpp..." << std::endl;
        std::string main_cpp = main_gen.generateMain(config);
        std::ofstream main_file(output_dir + "/main.cpp");
        main_file << main_cpp;
        main_file.close();
        
        // Generate CMakeLists.txt
        std::cout << "Generating CMakeLists.txt..." << std::endl;
        std::string cmake_content = cmake_gen.generateCMakeLists(config);
        std::ofstream cmake_file(output_dir + "/CMakeLists.txt");
        cmake_file << cmake_content;
        cmake_file.close();
        
        // Generate Docker files if enabled
        if (config.docker_enabled) {
            std::cout << "Generating Dockerfile..." << std::endl;
            std::string dockerfile_content = docker_gen.generateDockerfile(config);
            std::ofstream docker_file(output_dir + "/Dockerfile");
            docker_file << dockerfile_content;
            docker_file.close();
            
            std::cout << "Generating docker-compose.yml..." << std::endl;
            std::string compose_content = docker_gen.generateDockerCompose(config);
            std::ofstream compose_file(output_dir + "/docker-compose.yml");
            compose_file << compose_content;
            compose_file.close();
        }
        
        std::cout << "ETL process '" << config.name << "' generated successfully in: " << output_dir << std::endl;
        std::cout << "\nNext steps:" << std::endl;
        
        if (config.docker_enabled) {
            std::cout << "Docker deployment:" << std::endl;
            std::cout << "1. cd " << output_dir << std::endl;
            std::cout << "2. docker-compose up --build" << std::endl;
        } else {
            std::cout << "Local build:" << std::endl;
            std::cout << "1. cd " << output_dir << std::endl;
            std::cout << "2. mkdir build && cd build" << std::endl;
            std::cout << "3. cmake .." << std::endl;
            std::cout << "4. make" << std::endl;
            std::cout << "5. ./" << config.output_name << std::endl;
        }
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}