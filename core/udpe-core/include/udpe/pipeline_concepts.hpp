#pragma once

#include <concepts>
#include <vector>
#include <functional>

namespace udpe {

template<typename T, typename OutputDataType, typename ConfigType>
concept DataExtractor = requires(T t, const ConfigType& config) {
    { t.initialize(config) } -> std::same_as<bool>;
    { t.isConnected() } -> std::same_as<bool>;
    { t.setDataCallback(std::function<void(const OutputDataType&)>{}) } -> std::same_as<void>;
    { t.startBackgroundProcessing() } -> std::same_as<void>;
    { t.stop() } -> std::same_as<void>;
};

template<typename T, typename InputDataType, typename OutputDataType>
concept DataTransformer = requires(T t, const InputDataType& input_data) {
    { t.transform(input_data) } -> std::convertible_to<OutputDataType>;
    { t.canProcess(input_data) } -> std::same_as<bool>;
};

template<typename T, typename InputDataType>
concept DataLoader = requires(T t, const InputDataType& data) {
    { t.load(data) } -> std::same_as<bool>;
};

} // namespace udpe