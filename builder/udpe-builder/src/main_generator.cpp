#include "main_generator.hpp"
#include <sstream>
#include <algorithm>
#include <cctype>

namespace udpe::builder {

std::string MainGenerator::generateMain(const ETLProcessConfig& config) {
    std::ostringstream oss;
    
    oss << generateIncludes(config);
    oss << "\n";
    oss << generateConfigStructs(config);
    oss << "\n";
    oss << "int main() {\n";
    oss << "    try {\n";
    oss << generateConfigInitialization(config);
    oss << "\n";
    oss << generatePipelineSetup(config);
    oss << "\n";
    oss << "        // Run the pipeline\n";
    oss << "        pipeline.run();\n";
    oss << "        \n";
    oss << "        std::cout << \"ETL pipeline completed successfully\\n\";\n";
    oss << "        return 0;\n";
    oss << "    } catch (const std::exception& e) {\n";
    oss << "        std::cerr << \"Pipeline error: \" << e.what() << std::endl;\n";
    oss << "        return 1;\n";
    oss << "    }\n";
    oss << "}\n";
    
    return oss.str();
}

std::string MainGenerator::generateIncludes(const ETLProcessConfig& config) {
    std::ostringstream oss;
    
    oss << "#include <udpe/pipeline_builder.hpp>\n";
    oss << "#include <iostream>\n";
    oss << "#include <exception>\n\n";
    
    // Include extractor header
    oss << "#include <" << config.extractor.component << ".hpp>\n";
    
    // Include transform headers
    for (const auto& transform : config.transforms) {
        oss << "#include <" << transform.component << ".hpp>\n";
    }
    
    // Include loader header
    oss << "#include <" << config.loader.component << ".hpp>\n";
    
    return oss.str();
}

std::string MainGenerator::generateConfigStructs(const ETLProcessConfig& config) {
    std::ostringstream oss;
    
    // We'll use the config structs defined in the component headers
    // This assumes each component defines its own config struct
    oss << "using namespace udpe;\n";
    
    return oss.str();
}

std::string MainGenerator::generatePipelineSetup(const ETLProcessConfig& config) {
    std::ostringstream oss;
    
    oss << "        // Create pipeline using concept-based builder\n";
    oss << "        auto pipeline = PipelineBuilder::createAndInitialize(\n";
    oss << "            " << toCamelCase(config.extractor.name) << "Config{},\n";
    
    if (!config.transforms.empty()) {
        for (size_t i = 0; i < config.transforms.size(); ++i) {
            oss << "            " << toCamelCase(config.transforms[i].name) << "Config{}";
            if (i < config.transforms.size() - 1 || !config.loader.name.empty()) {
                oss << ",";
            }
            oss << "\n";
        }
    }
    
    if (!config.loader.name.empty()) {
        oss << "            " << toCamelCase(config.loader.name) << "Config{}\n";
    }
    
    oss << "        );\n";
    
    return oss.str();
}

std::string MainGenerator::generateConfigInitialization(const ETLProcessConfig& config) {
    std::ostringstream oss;
    
    oss << "        // Initialize configurations from YAML\n";
    
    // Generate config initialization for extractor
    if (config.extractor.config.IsDefined()) {
        oss << "        " << toCamelCase(config.extractor.name) << "Config "
            << toCamelCase(config.extractor.name) << "Config;\n";
        // TODO: Add YAML config parsing logic
    }

    // Generate config initialization for transforms
    for (const auto& transform : config.transforms) {
        if (transform.config.IsDefined()) {
            oss << "        " << toCamelCase(transform.name) << "Config "
                << toCamelCase(transform.name) << "Config;\n";
            // TODO: Add YAML config parsing logic
        }
    }

    // Generate config initialization for loader
    if (config.loader.config.IsDefined()) {
        oss << "        " << toCamelCase(config.loader.name) << "Config "
            << toCamelCase(config.loader.name) << "Config;\n";
        // TODO: Add YAML config parsing logic
    }
    
    return oss.str();
}

std::string MainGenerator::toCamelCase(const std::string& str) {
    if (str.empty()) return str;
    
    std::string result;
    bool capitalize_next = true;
    
    for (char c : str) {
        if (c == '-' || c == '_') {
            capitalize_next = true;
        } else if (capitalize_next) {
            result += std::toupper(c);
            capitalize_next = false;
        } else {
            result += std::tolower(c);
        }
    }
    
    return result;
}

} // namespace udpe::builder