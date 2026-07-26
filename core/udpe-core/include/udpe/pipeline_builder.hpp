#pragma once

#include "data_pipeline.hpp"
#include <optional>

namespace udpe {

class PipelineBuilder {
public:
    template<typename Extractor, typename Loader, typename... Transforms>
    static auto create() {
        return DataPipeline<Extractor, Loader, Transforms...>{};
    }
    
    template<typename Extractor, typename Loader, typename... Transforms, 
             typename ExtractorConfig, typename LoaderConfig, typename... TransformConfigs>
    static auto createAndInitialize(const ExtractorConfig& ext_config,
                                   const LoaderConfig& load_config,
                                   const TransformConfigs&... transform_configs) {
        auto pipeline = create<Extractor, Loader, Transforms...>();
        if (pipeline.initialize(ext_config, load_config, transform_configs...)) {
            return std::make_optional(std::move(pipeline));
        }
        return std::optional<decltype(pipeline)>{};
    }
};

} // namespace udpe