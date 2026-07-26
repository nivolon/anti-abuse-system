# Plugin Manager Library - Universal Data Source Management

## Core Concept

**Plugin Manager Library** - a reusable library for managing input plugins and output handlers across all trading platform systems. Each input plugin is paired with exactly one output handler, configured via JSON. Multiple output destinations can be implemented within a single output handler by the developer.

```
Input Plugin (MT4) → Output Handler (QuestDB)
Input Plugin (MT5) → Output Handler (PostgreSQL)  
Input Plugin (cTrader) → Output Handler (MultiDestination: QuestDB + Kafka)
```

## Architecture Components

### Input Plugin Interface
```cpp
// Each input plugin implements this interface
class IDataSourcePlugin {
public:
    virtual bool initialize(const std::unordered_map<std::string, std::string>& config) = 0;
    virtual bool start() = 0;
    virtual void stop() = 0;
    
    // Plugin Manager sets exactly one output handler
    virtual void setOutputHandler(std::unique_ptr<IDataOutputHandler> handler) = 0;
    
    virtual PluginStatus getStatus() const = 0;
    virtual int64_t getTradesProcessed() const = 0;
};
```

### Output Handler Interface
```cpp
// Each output handler implements this interface
class IDataOutputHandler {
public:
    virtual bool initialize(const std::unordered_map<std::string, std::string>& config) = 0;
    virtual bool writeTradeData(const TradeData& data) = 0;
    virtual bool writeBatch(const std::vector<TradeData>& batch) = 0;
    virtual void flush() = 0;
    virtual void shutdown() = 0;
};
```

### Plugin Manager Interface
```cpp
class PluginManager {
public:
    // Initialize with configuration
    bool initialize(const PluginManagerConfig& config);
    
    // Create all configured plugins with their output handlers
    std::vector<std::unique_ptr<IDataSourcePlugin>> createConfiguredPlugins();
    
    // Monitoring
    std::vector<PluginStatus> getPluginStatuses();
    PluginManagerStats getStats();
};
```

## Configuration Structure

### Simple Configuration (One Input → One Output)
```json
{
  "plugins": [
    {
      "name": "mt4_system",
      "input_plugin": {
        "library_path": "./plugins/libmt4_plugin.so",
        "config": {
          "connection_string": "DRIVER={SQL Server};SERVER=mt4-prod",
          "polling_interval_ms": "200"
        }
      },
      "output_handler": {
        "library_path": "./output_handlers/libquestdb_handler.so",
        "config": {
          "host": "localhost",
          "port": "9000",
          "table": "mt4_trades",
          "source_tag": "mt4"
        }
      }
    },
    {
      "name": "mt5_system",
      "input_plugin": {
        "library_path": "./plugins/libmt5_plugin.so",
        "config": {
          "api_endpoint": "https://mt5-api.broker.com",
          "polling_interval_ms": "100"
        }
      },
      "output_handler": {
        "library_path": "./output_handlers/libpostgres_handler.so",
        "config": {
          "connection": "postgresql://localhost/trading_db",
          "table": "mt5_trades"
        }
      }
    }
  ]
}
```

### Advanced Configuration (Multi-Destination Output Handler)
```json
{
  "plugins": [
    {
      "name": "mt4_multi_destination",
      "input_plugin": {
        "library_path": "./plugins/libmt4_plugin.so",
        "config": {
          "connection_string": "DRIVER={SQL Server};SERVER=mt4-prod",
          "polling_interval_ms": "200"
        }
      },
      "output_handler": {
        "library_path": "./output_handlers/libmulti_destination_handler.so",
        "config": {
          "destinations": "questdb,kafka",
          "questdb_host": "localhost",
          "questdb_port": "9000", 
          "questdb_table": "mt4_trades",
          "kafka_brokers": "kafka1:9092,kafka2:9092",
          "kafka_topic": "mt4_realtime"
        }
      }
    }
  ]
}
```

## System Interaction Diagram

```mermaid
graph TB
    subgraph "Trading Platforms"
        MT4[(MT4 Database)]
        MT5[(MT5 API)]
        CT[(cTrader API)]
    end
    
    subgraph "Plugin Manager Library"
        PM[Plugin Manager]
        CONFIG[JSON Configuration]
    end
    
    subgraph "Input Plugins (.so files)"
        MT4P[MT4 Plugin]
        MT5P[MT5 Plugin]
        CTP[cTrader Plugin]
    end
    
    subgraph "Output Handlers (.so files)"
        PG[PostgreSQL Handler]
        QDB[QuestDB Handler]
        MULTI[Multi-Destination Handler]
    end
    
    subgraph "Data Destinations"
        QUESTDB[(QuestDB)]
        POSTGRES[(PostgreSQL)]
        KAFKA[Kafka]
    end
    
    subgraph "Anti-Abuse System"
        AAS[Anti-Abuse Application]
    end
    
    CONFIG --> PM
    PM --> MT4P
    PM --> MT5P
    PM --> CTP
    
    PM --> QDB
    PM --> PG
    PM --> MULTI
    
    MT4P --> QDB
    MT5P --> PG
    CTP --> MULTI
    
    MT4 --> MT4P
    MT5 --> MT5P
    CT --> CTP
    
    PG --> POSTGRES
    QDB --> QUESTDB

    MULTI --> QUESTDB
    MULTI --> KAFKA
    
    PM --> AAS
    
    style PM fill:#e1f5fe
    style CONFIG fill:#f3e5f5
    style AAS fill:#e8f5e8
```

## Plugin Manager Core Implementation

### Plugin Creation Logic
```cpp
std::vector<std::unique_ptr<IDataSourcePlugin>> PluginManager::createConfiguredPlugins() {
    std::vector<std::unique_ptr<IDataSourcePlugin>> plugins;
    
    for (const auto& pluginConfig : config.plugins) {
        // 1. Load input plugin
        auto inputPlugin = loadInputPlugin(pluginConfig.inputPlugin);
        
        // 2. Load output handler  
        auto outputHandler = loadOutputHandler(pluginConfig.outputHandler);
        
        // 3. Connect output to input (1:1 relationship)
        inputPlugin->setOutputHandler(std::move(outputHandler));
        
        // 4. Initialize and store
        inputPlugin->initialize(pluginConfig.inputPlugin.config);
        plugins.push_back(std::move(inputPlugin));
    }
    
    return plugins;
}
```

## Custom Multi-Destination Output Handler Example

Developers can create sophisticated output handlers that write to multiple destinations:

```cpp
// libmulti_destination_handler.so - Custom output handler
class MultiDestinationOutputHandler : public IDataOutputHandler {
private:
    std::unique_ptr<QuestDBClient> questdbClient;
    std::unique_ptr<KafkaProducer> kafkaProducer;
    
    bool questdbEnabled = false;
    bool kafkaEnabled = false;
    
public:
    bool initialize(const std::unordered_map<std::string, std::string>& config) override {
        std::string destinations = config.at("destinations");
        
        // Parse destinations list
        if (destinations.find("questdb") != std::string::npos) {
            questdbClient = std::make_unique<QuestDBClient>();
            if (questdbClient->connect(config.at("questdb_host"), 
                                     std::stoi(config.at("questdb_port")))) {
                questdbEnabled = true;
            }
        }
        
        if (destinations.find("kafka") != std::string::npos) {
            kafkaProducer = std::make_unique<KafkaProducer>();
            if (kafkaProducer->initialize(config.at("kafka_brokers"))) {
                kafkaEnabled = true;
            }
        }
        
        return questdbEnabled || kafkaEnabled;
    }
    
    bool writeTradeData(const TradeData& data) override {
        bool success = true;
        
        // Write to QuestDB for primary storage
        if (questdbEnabled) {
            if (!questdbClient->insert(data)) {
                printf("Failed to write to QuestDB\n");
                success = false;
            }
        }
        
        // Stream to Kafka for real-time processing
        if (kafkaEnabled) {
            if (!kafkaProducer->send(data)) {
                printf("Failed to send to Kafka\n");
                // Don't mark as failure - streaming is optional
            }
        }
        
        return success;
    }
    
    void flush() override {
        if (questdbEnabled) questdbClient->flush();
        if (kafkaEnabled) kafkaProducer->flush();
    }
};

// Export factory function
extern "C" std::unique_ptr<IDataOutputHandler> createOutputHandler() {
    return std::make_unique<MultiDestinationOutputHandler>();
}
```

## Usage Example: Anti-Abuse System

### Configuration File (antiabuse_config.json)
```json
{
  "plugins": [
    {
      "name": "mt4_antiabuse",
      "input_plugin": {
        "library_path": "./plugins/libmt4_plugin.so",
        "config": {
          "connection_string": "DRIVER={SQL Server};SERVER=mt4-server",
          "polling_interval_ms": "200",
          "reliability_score": "0.9"
        }
      },
      "output_handler": {
        "library_path": "./output_handlers/libquestdb_handler.so",
        "config": {
          "host": "localhost",
          "port": "9000",
          "table": "antiabuse_trades",
          "source_tag": "mt4"
        }
      }
    },
    {
      "name": "mt5_antiabuse",
      "input_plugin": {
        "library_path": "./plugins/libmt5_plugin.so",
        "config": {
          "api_endpoint": "https://mt5-api.broker.com",
          "polling_interval_ms": "100",
          "reliability_score": "1.0"
        }
      },
      "output_handler": {
        "library_path": "./output_handlers/libquestdb_handler.so",
        "config": {
          "host": "localhost",
          "port": "9000",
          "table": "antiabuse_trades", 
          "source_tag": "mt5"
        }
      }
    }
  ]
}
```

### Anti-Abuse System Implementation
```cpp
#include "plugin_manager.h"

class AntiAbuseSystem {
private:
    std::unique_ptr<PluginManager> pluginManager;
    std::vector<std::unique_ptr<IDataSourcePlugin>> dataSourcePlugins;
    
public:
    bool initialize() {
        // 1. Create Plugin Manager
        pluginManager = std::make_unique<PluginManager>();
        
        // 2. Load configuration
        PluginManagerConfig config = PluginConfigManager::loadFromFile("antiabuse_config.json");
        
        // 3. Initialize Plugin Manager
        if (!pluginManager->initialize(config)) {
            printf("Failed to initialize Plugin Manager\n");
            return false;
        }
        
        // 4. Create all configured plugins
        dataSourcePlugins = pluginManager->createConfiguredPlugins();
        if (dataSourcePlugins.empty()) {
            printf("No plugins were created\n");
            return false;
        }
        
        // 5. Start all plugins
        for (auto& plugin : dataSourcePlugins) {
            if (!plugin->start()) {
                printf("Failed to start plugin\n");
                return false;
            }
        }
        
        printf("Anti-Abuse System: %zu plugins started\n", dataSourcePlugins.size());
        return true;
    }
    
    void shutdown() {
        for (auto& plugin : dataSourcePlugins) {
            plugin->stop();
        }
        printf("Anti-Abuse System shut down\n");
    }
    
    void printStatus() {
        auto statuses = pluginManager->getPluginStatuses();
        printf("\n=== Plugin Status ===\n");
        for (const auto& status : statuses) {
            printf("Plugin: %s, Status: %s, Trades: %ld\n", 
                   status.name.c_str(), status.statusText.c_str(), status.tradesProcessed);
        }
    }
};
```

## Key Benefits

### 1. **Simplicity**
- **One-to-one relationship**: Each input plugin has exactly one output handler
- **Clear responsibility**: Input plugins handle data extraction, output handlers handle data persistence
- **Easy debugging**: Simple data flow path

### 2. **Flexibility Through Custom Output Handlers**
- **Multi-destination support**: Developers can create output handlers that write to multiple destinations
- **Custom logic**: Output handlers can implement filtering, transformation, routing logic
- **Independent development**: Output handlers developed separately from input plugins

### 3. **Reusable Architecture**
- **Plugin Manager Library**: Same library used across Anti-Abuse, OMS, RMS systems
- **Standard interfaces**: Consistent APIs across all components
- **Configuration-driven**: No code changes needed to add new plugins

### 4. **Easy Integration**
- **Drop-in plugins**: Add `.so` file + update config = ready to go
- **No service dependencies**: Each system manages its own plugins independently

## File Structure
```
/trading-platform/
├── lib/
│   └── libplugin_manager.so          # Reusable Plugin Manager Library
├── plugins/
│   ├── libmt4_plugin.so              # MT4 input plugin
│   ├── libmt5_plugin.so              # MT5 input plugin
│   └── libctrader_plugin.so          # cTrader input plugin
├── output_handlers/
│   ├── libquestdb_handler.so         # QuestDB output handler
│   ├── libpostgres_handler.so        # PostgreSQL output handler
│   └── libmulti_destination_handler.so # Custom multi-destination handler
└── systems/
    ├── anti-abuse/
    │   ├── anti_abuse_system         # Uses Plugin Manager Library
    │   └── antiabuse_config.json     # System-specific configuration
    ├── oms/
    │   ├── oms_system                # Uses Plugin Manager Library
    │   └── oms_config.json           # System-specific configuration
    └── rms/
        ├── rms_system                # Uses Plugin Manager Library
        └── rms_config.json           # System-specific configuration
```

This architecture provides maximum flexibility while maintaining simplicity - one input plugin paired with one output handler, with the ability to implement sophisticated multi-destination logic within custom output handlers.