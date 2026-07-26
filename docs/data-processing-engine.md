# Unified Data Processing Engine (UDPE) - Technical Specification

## Executive Summary

The Unified Data Processing Engine is a modular, compile-time optimized data processing architecture designed to eliminate code duplication across trading platform systems (Anti-Abuse, OMS, RMS) through independent, reusable components. The architecture uses C++20 concepts and templates to create flexible data pipelines from independently developed extractors, transformers, and loaders, enabling maximum code reuse while maintaining system-specific functionality and zero-runtime overhead.

## Architecture Overview

```mermaid
graph LR
    subgraph "Extract Components"
        MT4[MT4 Extractor]
        MT5[MT5 Extractor]
    end
    
    subgraph "Transform Components"
        NORM[Normalize Transform]
        RISK[Risk Transform]
        VALID[Order Validation Transform]
    end
    
    subgraph "Load Components"
        QDB[QuestDB Loader]
        PG[PostgreSQL Loader]
    end
    
    MT4 --> NORM
    MT5 --> NORM
    
    NORM --> RISK
    NORM --> VALID
    
    RISK --> QDB
    VALID --> PG
    
    classDef extract fill:green
    classDef transform fill:red
    classDef load fill:blue
    
    class MT4,MT5 extract
    class NORM,RISK,VALID transform
    class QDB,PG load
```

## Core Components

### Component Concepts

Type-safe concepts for independent component development:

```cpp
template<typename T>
concept DataExtractor = requires(T t, const DataSourceConfig& config) {
    { t.initialize(config) } -> std::same_as<bool>;
    { t.isConnected() } -> std::same_as<bool>;
    { t.setDataCallback(std::function<void(const std::vector<TradeData>&)>{}) } -> std::same_as<void>;
    { t.startBackgroundProcessing() } -> std::same_as<void>;
    { t.stop() } -> std::same_as<void>;
};

template<typename T>
concept DataTransformer = requires(T t, const TradeData& data) {
    { t.transform(data) } -> std::convertible_to<TradeData>;
    { t.canProcess(data) } -> std::same_as<bool>;
};

template<typename T>
concept DataLoader = requires(T t, const TradeData& data) {
    { t.load(data) } -> std::same_as<bool>;
    { t.loadBatch(std::vector<TradeData>{}) } -> std::same_as<bool>;
};
```

### Pipeline Template

Flexible pipeline composition from independent components:

```cpp
template<DataExtractor Extractor, DataLoader Loader, DataTransformer... Transforms>
class DataPipeline {
private:
    Extractor extractor;
    Loader loader;
    std::tuple<Transforms...> transforms;
    
    template<size_t I = 0>
    TradeData applyTransforms(TradeData data) {
        if constexpr (I < sizeof...(Transforms)) {
            auto& transform = std::get<I>(transforms);
            if (transform.canProcess(data)) {
                data = transform.transform(data);
            }
            return applyTransforms<I + 1>(data);
        }
        return data;
    }
    
public:
    template<typename ExtractorConfig, typename LoaderConfig, typename... TransformConfigs>
    bool initialize(const ExtractorConfig& ext_config, 
                   const LoaderConfig& load_config,
                   const TransformConfigs&... transform_configs) {
        return extractor.initialize(ext_config) &&
               loader.initialize(load_config) &&
               (std::get<Transforms>(transforms).initialize(transform_configs) && ...);
    }
    
    void stop() {
        extractor.stop();
    }
    
    void startProcessing() {
        // Register event handler for when new data arrives
        extractor.setDataCallback([this](const std::vector<TradeData>& newData) {
            onDataAvailable(newData);
        });
        
        // Start extractor monitoring in background
        extractor.startBackgroundProcessing();
        
        while (extractor.isConnected()) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        
        // Cleanup when done
        extractor.stop();
    }
    
private:
    void onDataAvailable(const std::vector<TradeData>& rawData) {
        std::vector<TradeData> processedData;
        
        for (auto& data : rawData) {
            auto transformed = applyTransforms(data);
            processedData.push_back(transformed);
        }
        
        loader.loadBatch(processedData);
    }
};
```

## Component Implementation Examples

### MT4Extractor Event-Driven Implementation

```cpp
class MT4Extractor {
private:
    std::function<void(const std::vector<TradeData>&)> dataCallback;
    std::thread backgroundThread;
    std::atomic<bool> running{false};
    SQLHDBC connection;
    
public:
    bool initialize(const MT4Config& config) {
        // Initialize SQL Server connection
        return connectToDatabase(config.connection_string);
    }
    
    void setDataCallback(std::function<void(const std::vector<TradeData>&)> callback) {
        dataCallback = callback;
    }
    
    void startBackgroundProcessing() {
        running = true;
        backgroundThread = std::thread([this]() {
            while (running && isConnected()) {
                auto newTrades = pollForNewTrades();
                if (!newTrades.empty()) {
                    dataCallback(newTrades); // Triggers onDataAvailable in pipeline
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
            }
        });
    }
    
    void stop() {
        running = false;
        if (backgroundThread.joinable()) {
            backgroundThread.join();
        }
    }
    
    bool isConnected() {
        return connection != nullptr;
    }
    
private:
    std::vector<TradeData> pollForNewTrades() {
        // SELECT * FROM trades WHERE processed = 0
        // Mark as processed = 1 after reading
        auto trades = executeQuery("SELECT * FROM trades WHERE processed = 0");
        if (!trades.empty()) {
            markAsProcessed(trades);
        }
        return trades;
    }
};
```

## System Implementation Examples

### Anti-Abuse System Implementation

```cpp
// antiabuse_system.cpp - using independently developed components
#include "mt4_extractor.hpp"      // Your MT4 extractor component
#include "questdb_loader.hpp"     // Your QuestDB loader component
#include "risk_transform.hpp"     // Your risk transform component

class AntiAbuseSystem {
private:
    // Compose pipeline from your independent components
    using MyPipeline = DataPipeline<MT4Extractor, QuestDBLoader, RiskTransform>;
    MyPipeline pipeline;
    
public:
    bool initialize() {
        // Configure your independently developed components
        MT4Config mt4Config{
            .connection_string = "DRIVER={SQL Server};SERVER=mt4-prod;DATABASE=MT4;",
            .polling_interval = 200
        };
        
        QuestDBConfig questConfig{
            .host = "localhost",
            .port = 9009,
            .table = "antiabuse_trades"
        };
        
        RiskConfig riskConfig{
            .model_path = "/models/antiabuse_risk_model.bin",
            .threshold = 0.8
        };
        
        // Initialize pipeline with your component configurations
        return pipeline.initialize(mt4Config, questConfig, riskConfig);
    }
    
    void start() {
        std::cout << "Starting Anti-Abuse data processing...\n";
        pipeline.startProcessing();
    }
    
    void stop() {
        std::cout << "Stopping Anti-Abuse system...\n";
        pipeline.stop();
    }
};

// main.cpp for Anti-Abuse system
#include <signal.h>

std::unique_ptr<AntiAbuseSystem> globalSystem;

void signalHandler(int signum) {
    if (globalSystem) {
        globalSystem->stop();
    }
    exit(signum);
}

int main() {
    globalSystem = std::make_unique<AntiAbuseSystem>();
    
    // Setup signal handler for graceful shutdown
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    if (!globalSystem->initialize()) {
        std::cerr << "Failed to initialize Anti-Abuse system\n";
        return 1;
    }
    
    globalSystem->start();
    return 0;
}
```

### OMS System Implementation (Component Reuse)

```cpp
// oms_system.cpp - reusing the same MT4Extractor, different loader/transform
#include "mt4_extractor.hpp"              // SAME extractor - no code duplication!
#include "postgresql_loader.hpp"          // Different loader for OMS
#include "order_validation_transform.hpp" // Different transform for OMS

class OMSSystem {
private:
    // Different combination of the same reusable components
    using OMSPipeline = DataPipeline<MT4Extractor, PostgreSQLLoader, OrderValidationTransform>;
    OMSPipeline pipeline;
    
public:
    bool initialize() {
        // Same MT4 config - no duplication!
        MT4Config mt4Config{
            .connection_string = "DRIVER={SQL Server};SERVER=mt4-prod;DATABASE=MT4;",
            .polling_interval = 100  // Different interval for OMS
        };
        
        // Different loader configuration
        PostgreSQLConfig pgConfig{
            .connection_string = "postgresql://localhost/oms_db",
            .table = "orders"
        };
        
        OrderValidationConfig validationConfig{
            .strict_mode = true,
            .max_volume = 1000000
        };
        
        return pipeline.initialize(mt4Config, pgConfig, validationConfig);
    }
    
    void start() {
        std::cout << "Starting OMS data processing...\n";
        pipeline.startProcessing();
    }
    
    void stop() {
        std::cout << "Stopping OMS system...\n";
        pipeline.stop();
    }
};
```

## Development Workflow

### Independent Component Development Structure

```
/component_development/
├── extractors/
│   ├── mt4_extractor/
│   │   ├── include/mt4_extractor.hpp
│   │   ├── src/mt4_extractor.cpp
│   │   ├── tests/mt4_extractor_tests.cpp
│   │   └── CMakeLists.txt              # Independent build system
│   ├── mt5_extractor/
│   └── ctrader_extractor/
├── transformers/
│   ├── risk_transform/
│   │   ├── include/risk_transform.hpp
│   │   ├── src/risk_transform.cpp
│   │   ├── tests/risk_transform_tests.cpp
│   │   └── CMakeLists.txt
│   ├── normalize_transform/
│   └── order_validation_transform/
├── loaders/
│   ├── questdb_loader/
│   │   ├── include/questdb_loader.hpp
│   │   ├── src/questdb_loader.cpp
│   │   ├── tests/questdb_loader_tests.cpp
│   │   └── CMakeLists.txt
│   ├── postgresql_loader/
│   └── influxdb_loader/
└── pipeline_framework/
    ├── include/data_pipeline.hpp       # Core pipeline template
    ├── include/pipeline_concepts.hpp   # Component concepts
    └── include/pipeline_builder.hpp    # Builder utilities
```

### CMake Integration for Component Reuse

```cmake
# Main CMakeLists.txt for system integration
project(TradingPlatform)

# Include independently developed components
add_subdirectory(extractors/mt4_extractor)
add_subdirectory(extractors/mt5_extractor)
add_subdirectory(transformers/risk_transform)
add_subdirectory(loaders/questdb_loader)
add_subdirectory(loaders/postgresql_loader)

# Anti-Abuse system - specific component combination
add_executable(antiabuse_system
    systems/antiabuse/antiabuse_system.cpp
    systems/antiabuse/main.cpp
)

target_link_libraries(antiabuse_system 
    mt4_extractor        # Your independently developed extractor
    questdb_loader       # Your independently developed loader
    risk_transform       # Your independently developed transformer
)

# OMS system - different combination, SAME components
add_executable(oms_system
    systems/oms/oms_system.cpp
    systems/oms/main.cpp
)

target_link_libraries(oms_system
    mt4_extractor                # SAME extractor - no duplication!
    postgresql_loader            # Different loader
    order_validation_transform   # Different transformer
)
```

## Key Benefits

### Zero Code Duplication
- **Shared Extractors**: MT4Extractor written once, used by all systems
- **Reusable Transformers**: Risk, Normalize transforms shared across systems
- **Flexible Loaders**: Different storage for different systems

### Independent Development
- **Component Isolation**: Each extractor/transformer/loader developed separately
- **Easy Testing**: Unit tests for each component independently
- **Mix and Match**: Combine components to create different system pipelines

### Compile-Time Optimization
- **Template Expansion**: Full inlining and optimization
- **Type Safety**: Concepts ensure correct component interfaces
- **Zero Runtime Overhead**: All pipeline composition at compile-time

This modular architecture solves the code duplication problem while maintaining flexibility and performance through independent, reusable components that can be combined into different system pipelines.