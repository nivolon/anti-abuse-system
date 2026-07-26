#pragma once

#include "pipeline_concepts.hpp"
#include <tuple>

namespace udpe {

// Helper to get transform chain types
template<typename InputType, typename... Transforms>
struct TransformChain;

template<typename InputType>
struct TransformChain<InputType> {
    using type = InputType;
};

template<typename InputType, typename FirstTransform, typename... RestTransforms>
struct TransformChain<InputType, FirstTransform, RestTransforms...> {
    using FirstOutput = decltype(std::declval<FirstTransform>().transform(std::declval<InputType>()));
    using type = typename TransformChain<FirstOutput, RestTransforms...>::type;
};

template<typename InputType, typename... Transforms>
using TransformChainResult = typename TransformChain<InputType, Transforms...>::type;

template<typename ExtractorType, 
         typename LoaderType,
         typename... TransformTypes>
class DataPipeline {
private:
    ExtractorType extractor;
    LoaderType loader;
    std::tuple<TransformTypes...> transforms;
    
    template<typename CurrentType, size_t I = 0>
    constexpr auto applyTransforms(CurrentType data) const {
        if constexpr (I < sizeof...(TransformTypes)) {
            const auto& transform = std::get<I>(transforms);
            if (transform.canProcess(data)) {
                auto transformed_data = transform.transform(data);
                return applyTransforms<decltype(transformed_data), I + 1>(transformed_data);
            } else {
                return applyTransforms<CurrentType, I + 1>(data);
            }
        } else {
            return data;
        }
    }
    
public:
    
    template<typename ExtractorConfig, typename LoaderConfig, typename... TransformConfigs>
    [[nodiscard]] bool initialize(const ExtractorConfig& ext_config, 
                                  const LoaderConfig& load_config,
                                  const TransformConfigs&... transform_configs) {
        return extractor.initialize(ext_config) &&
               loader.initialize(load_config) &&
               (std::get<TransformTypes>(transforms).initialize(transform_configs) && ...);
    }
    
    template<typename ExtractorDataType>
    void setDataCallback() {
        extractor.setDataCallback([this](const ExtractorDataType& rawData) {
            processData(rawData);
        });
    }
    
    template<typename ExtractorDataType>
    void processData(const ExtractorDataType& rawData) {
        auto transformedData = applyTransforms(rawData);
        loader.load(transformedData);
    }
    
    [[nodiscard]] constexpr ExtractorType& getExtractor() noexcept { return extractor; }
    [[nodiscard]] constexpr const ExtractorType& getExtractor() const noexcept { return extractor; }
    
    [[nodiscard]] constexpr LoaderType& getLoader() noexcept { return loader; }
    [[nodiscard]] constexpr const LoaderType& getLoader() const noexcept { return loader; }
    
    template<size_t I>
    [[nodiscard]] constexpr auto& getTransform() noexcept { return std::get<I>(transforms); }
    
    template<size_t I>
    [[nodiscard]] constexpr const auto& getTransform() const noexcept { return std::get<I>(transforms); }
};

} // namespace udpe