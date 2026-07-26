# Anti-Abuse System Architecture Overview

## System Architecture

The Anti-Abuse System is a high-performance, multi-tenant trading monitoring platform designed to detect violations and assess risk across multiple prop trading firms.

### Core Architecture Principles

- **Dual Plugin System**: 
  - Data Source Plugins for platform-specific data ingestion
  - Detection Plugins for risk analysis algorithms
- **Four-Engine Design**: 
  - Multi-Source Data Engine (data ingestion)
  - Three Processing Engines (violation, risk, pattern detection)
- **Multi-Tenant Isolation**: Complete data and configuration separation per broker
- **ETL + Analytics Pipeline**: Data Sources → ETL → Storage → Analytics → Alerts
- **Hot Configuration Reload**: Runtime configuration changes per engine without service restart

## Database Selection

**Note:** The architecture currently specifies QuestDB as the primary time-series database. However, **performance testing should be conducted** to validate the optimal database choice for specific deployment requirements:

**Database Strategy:**
- **QuestDB**: All trading data with real-time query capabilities

**Performance benchmarks should include:** ingestion rates, query latency, storage efficiency, concurrent user load, and memory usage under realistic trading volumes.

## System Components

### 1. Dual Plugin System Architecture

```mermaid
graph TB
    subgraph "Trading Platforms"
        MT4[(MT4 Databases)]
        MT5[(MT5 Databases)]
        CTRADER[cTrader APIs]
        DXTRADE[DXTrade APIs]
        CUSTOM[Custom APIs]
    end
    
    subgraph "Data Source Plugins (Self-Contained ETL)"
        MT4P[MT4 Plugin<br/>Extract → Transform → Load]
        MT5P[MT5 Plugin<br/>Extract → Transform → Load]
        CTRADEP[cTrader Plugin<br/>Extract → Transform → Load]
        DXTP[DXTrade Plugin<br/>Extract → Transform → Load]
        CUSTOMP[Custom Plugin<br/>Extract → Transform → Load]
    end
    
    subgraph "Direct Database Access"
        QUEST[(QuestDB<br/>All Trading Data)]
    end
    
    subgraph "Processing Engines"
        VE[Violation Engine<br/>Port 8001<br/>Source-specific configs]
        RSE[Risk Scoring Engine<br/>Port 8002<br/>Source-specific configs]
        PDE[Pattern Detection Engine<br/>Port 8003<br/>Source-specific configs]
    end
    
    subgraph "Output"
        MQ[Message Queue<br/>Alerts & Events]
    end
    
    MT4 --> MT4P
    MT5 --> MT5P
    CTRADER --> CTRADEP
    DXTRADE --> DXTP
    CUSTOM --> CUSTOMP
    
    MT4P --> QUEST
    MT5P --> QUEST
    CTRADEP --> QUEST
    DXTP --> QUEST
    CUSTOMP --> QUEST
    
    QUEST --> VE
    QUEST --> RSE
    QUEST --> PDE
    
    VE --> MQ
    RSE --> MQ
    PDE --> MQ
```

**Self-Contained Data Source Plugins:**

**MT4 Data Source Plugin:**
- **Extract**: ODBC connection to MT4 database, polling for new trades
- **Transform**: Raw MT4 data → Unified TradeRecord format with source tagging
- **Load**: Direct writes to QuestDB with time-series optimization

**MT5 Data Source Plugin:**
- **Extract**: Native MT5 API + database polling for trade data
- **Transform**: MT5 format → Unified format with enhanced timing precision
- **Load**: Direct database writes with higher reliability scoring

**cTrader Data Source Plugin:**
- **Extract**: WebSocket API + REST API backup for real-time trade streams
- **Transform**: cTrader JSON → Unified format with institutional tagging
- **Load**: Direct writes with institutional account adjustments

**DXTrade Data Source Plugin:**
- **Extract**: WebSocket streaming API for real-time trade data
- **Transform**: DXTrade format → Unified format with platform-specific metadata
- **Load**: Direct database writes with source-specific configuration

**Custom API Plugin:**
- **Extract**: Configurable HTTP/WebSocket connectors
- **Transform**: Flexible transformation based on source configuration
- **Load**: Direct writes with custom reliability and validation rules

**Key Architecture Benefits:**
- **Plugin Independence**: Each plugin manages its own ETL lifecycle
- **Source-Specific Logic**: Each plugin optimizes for its platform characteristics
- **Parallel Processing**: All plugins can write simultaneously without coordination
- **Fault Isolation**: Plugin failures don't affect other data sources

### 2. Independent Plugin ETL Architecture

```mermaid
graph TB
    subgraph "MT4 Plugin Internal ETL"
        MT4_EXTRACT[Extract from MT4 DB<br/>ODBC polling 200ms]
        MT4_TRANSFORM[Transform MT4 → Unified<br/>Add source tags + reliability: 0.9]
        MT4_LOAD[Load Direct to Storage<br/>QuestDB]
    end
    
    subgraph "MT5 Plugin Internal ETL"
        MT5_EXTRACT[Extract from MT5 API<br/>Native API + polling 100ms]
        MT5_TRANSFORM[Transform MT5 → Unified<br/>Add source tags + reliability: 1.0]
        MT5_LOAD[Load Direct to Storage<br/>QuestDB]
    end
    
    subgraph "cTrader Plugin Internal ETL"
        CT_EXTRACT[Extract from cTrader<br/>WebSocket real-time stream]
        CT_TRANSFORM[Transform cTrader → Unified<br/>Add institutional tags + reliability: 0.95]
        CT_LOAD[Load Direct to Storage<br/>QuestDB]
    end
    
    subgraph "Shared Storage"
        QUEST[(QuestDB<br/>All source data)]
    end
    
    MT4_EXTRACT --> MT4_TRANSFORM
    MT4_TRANSFORM --> MT4_LOAD
    MT4_LOAD --> QUEST
    
    MT5_EXTRACT --> MT5_TRANSFORM
    MT5_TRANSFORM --> MT5_LOAD
    MT5_LOAD --> QUEST
    
    CT_EXTRACT --> CT_TRANSFORM
    CT_TRANSFORM --> CT_LOAD
    CT_LOAD --> QUEST
```

**Independent ETL Implementation:**

**Each Plugin Operates Independently:**
1. **Extract**: Platform-specific data retrieval (MT4 ODBC, MT5 API, cTrader WebSocket)
2. **Transform**: Convert to unified format + add source metadata (reliability, tags)
3. **Load**: Direct writes to QuestDB with optimized time-series partitioning

**Plugin Self-Management:**
- **Connection Management**: Each plugin maintains its own connections
- **Error Handling**: Independent retry logic and failure recovery
- **Rate Limiting**: Plugin-specific polling intervals and rate controls
- **Data Validation**: Source-specific validation rules before database writes

**Database Write Strategy:**
- **QuestDB**: All trading data with full trade details, source tagging, and real-time query capabilities
- **Concurrent Writes**: All plugins write simultaneously without coordination
- **Source Isolation**: Each plugin tags data with its source identifier
- **Real-time Access**: QuestDB's LATEST BY queries provide instant access to current account states

### 3. Source-Tagged Data Architecture

```mermaid
graph TB
    subgraph "Multi-Source Data Storage"
        QUEST_TAGGED[(QuestDB with Source Tags<br/>trades_stream table)]
    end
    
    subgraph "Source-Specific Processing"
        VE_CONFIG[Violation Engine<br/>Source-Specific Configs]
        RSE_CONFIG[Risk Scoring Engine<br/>Source-Specific Configs]
        PDE_CONFIG[Pattern Detection Engine<br/>Source-Specific Configs]
    end
    
    subgraph "Source-Aware Detection"
        MT4_RULES[MT4 Rules<br/>threshold: 500, confidence: 0.9]
        MT5_RULES[MT5 Rules<br/>threshold: 750, confidence: 1.0]
        CTRADER_RULES[cTrader Rules<br/>threshold: 600, institutional: true]
    end
    
    subgraph "Multi-Source Risk Aggregation"
        AGGREGATOR[Risk Score Aggregator<br/>Weighted by Source Reliability]
        FINAL_SCORE[Final Risk Score<br/>Multi-source confidence]
    end
    
    QUEST_TAGGED --> VE_CONFIG
    QUEST_TAGGED --> RSE_CONFIG
    QUEST_TAGGED --> PDE_CONFIG
    
    VE_CONFIG --> MT4_RULES
    VE_CONFIG --> MT5_RULES
    VE_CONFIG --> CTRADER_RULES
    
    MT4_RULES --> AGGREGATOR
    MT5_RULES --> AGGREGATOR
    CTRADER_RULES --> AGGREGATOR
    
    AGGREGATOR --> FINAL_SCORE
```

**Multi-Source Risk Scoring:**
Each account gets risk scores from multiple sources, weighted by reliability and aggregated into final score with confidence level.

### 4. Shared Detection Plugin Library System

```mermaid
graph TB
    subgraph "Plugin Libraries Storage"
        PLUGINDIR[Plugin Directory<br/>daily_loss_detector.so<br/>correlation_detector.so<br/>martingale_detector.so<br/>drawdown_detector.so]
    end
    
    subgraph "Engine-Specific Configurations"
        VCONFIG[Violation Rules Config<br/>broker_1_violations.json]
        RCONFIG[Risk Scoring Config<br/>broker_1_risk_weights.json] 
        PCONFIG[Pattern Detection Config<br/>broker_1_patterns.json]
    end
    
    subgraph "Independent Processing Engines"
        VE[Violation Detection Engine<br/>Port 8001]
        RSE[Risk Scoring Engine<br/>Port 8002]
        PDE[Pattern Detection Engine<br/>Port 8003]
    end
    
    PLUGINDIR --> VE
    PLUGINDIR --> RSE
    PLUGINDIR --> PDE
    
    VCONFIG --> VE
    RCONFIG --> RSE
    PCONFIG --> PDE
```

**How Plugin System Works:**

1. **Plugin Storage**: All detection algorithms stored as shared libraries (.so/.dll) in system directory
2. **Engine Independence**: Each engine is a separate service with its own configuration
3. **Shared Logic**: Same plugin library used by different engines with different parameters
4. **Configuration Per Engine**: 
   - Violation Engine: Binary thresholds (violation_threshold: 500.0)
   - Risk Engine: Weight factors (weight: 35.0, risk_threshold: 0.7)
   - Pattern Engine: Pattern parameters (sequence_length: 5, confidence: 0.8)

### 3. Three Independent Processing Engines

```mermaid
graph TB
    subgraph "Data Sources"
        CH[(QuestDB)]
    end
    
    subgraph "Violation Detection Engine"
        VE[Violation Processor] --> VPLUG[Plugin Library]
        VPLUG --> VALERT[Send Alert if violation]
    end
    
    subgraph "Risk Scoring Engine"
        RSE[Risk Processor] --> RPLUG[Plugin Library]
        RPLUG --> RSCORE[Update Risk Score]
    end
    
    subgraph "Pattern Detection Engine"
        PDE[Pattern Processor] --> PPLUG[Plugin Library]
        PPLUG --> PATTERN[Detect Trading Patterns]
    end
    
    CH --> VE
    CH --> RSE
    CH --> PDE
    
    VALERT --> MQ[Message Queue]
    RSCORE --> MQ
    PATTERN --> MQ
```

**Engine Operations:**
- **Violation Engine**: Binary true/false results → Immediate alerts to message queue
- **Risk Scoring Engine**: Weighted calculation (0-100) → Updates QuestDB risk_scores table
- **Pattern Detection Engine**: Complex pattern analysis → Alerts for suspicious patterns
- **Independent Processing**: Each engine processes data independently with separate configs

### 4. Configuration Management System

```mermaid
graph TB
    API[REST API] --> VALIDATOR[Configuration Validator]
    VALIDATOR --> DB[(Database)]
    DB --> HOTRELOAD[Hot Reload Manager]
    HOTRELOAD --> ENGINES[Detection Engines]
    HOTRELOAD --> WS[WebSocket Notifications]
    
    PLUGINDIR[Plugin Directory] --> RESTART[Service Restart]
    RESTART --> DISCOVERY[Plugin Discovery]
```

**Configuration Types:**
- **Plugin Loading**: Requires service restart
- **Violation Rules**: Hot-reloadable per broker
- **Risk Scoring Weights**: Hot-reloadable per broker
- **Plugin Parameters**: Hot-reloadable per broker

### 5. Multi-Tenant Isolation

```mermaid
graph TB
    BROKER1[Broker 1] --> CONFIG1[Configuration Set 1]
    BROKER2[Broker 2] --> CONFIG2[Configuration Set 2]
    BROKER3[Broker N] --> CONFIG3[Configuration Set N]
    
    CONFIG1 --> RULES1[Violation Rules]
    CONFIG1 --> WEIGHTS1[Risk Weights]
    
    CONFIG2 --> RULES2[Violation Rules]
    CONFIG2 --> WEIGHTS2[Risk Weights]
    
    CONFIG3 --> RULES3[Violation Rules]
    CONFIG3 --> WEIGHTS3[Risk Weights]
    
    RULES1 --> SHARED[Shared Plugin Pool]
    RULES2 --> SHARED
    RULES3 --> SHARED
    
    WEIGHTS1 --> SHARED
    WEIGHTS2 --> SHARED
    WEIGHTS3 --> SHARED
```

**Isolation Features:**
- **Data Separation**: QuestDB partitioning by broker_id
- **Configuration Isolation**: Independent plugin configurations per broker
- **Processing Isolation**: Thread-safe tenant-specific processing
- **API Security**: Broker-specific API keys and access control

## Data Flow Architecture

### Complete Data Processing Flow

```mermaid
sequenceDiagram
    participant PLATFORMS as Trading Platforms<br/>(MT4/MT5/cTrader/DXTrade)
    participant DSP as Data Source Plugins
    participant QUEST as QuestDB Storage
    participant VE as Violation Engine<br/>(Port 8001)
    participant RSE as Risk Scoring Engine<br/>(Port 8002) 
    participant PDE as Pattern Detection Engine<br/>(Port 8003)
    participant MQ as Message Queue
    
    Note over PLATFORMS: New trade occurs
    PLATFORMS->>DSP: Raw trade data
    DSP->>DSP: Extract → Transform → Load
    DSP->>QUEST: Direct write with source tags
    
    Note over VE,PDE: Independent processing engines with direct QuestDB access
    
    par Real-time Violation Detection
        QUEST->>VE: Get account state (LATEST BY queries)
        VE->>VE: Check with detection plugins
        VE->>MQ: Send violation alert
    and Risk Score Calculation
        QUEST->>RSE: Historical + current data
        RSE->>RSE: Calculate with plugins + weights
        RSE->>MQ: Send risk score update
    and Pattern Analysis
        QUEST->>PDE: Correlation data across sources
        PDE->>PDE: Analyze with plugins
        PDE->>MQ: Send pattern alert
    end
```

**Data Flow Components:**

**Input Layer:**
- **Trading Platforms**: Multiple sources (MT4/MT5, cTrader, DXTrade, Custom APIs)
- **Data Source Plugins**: Platform-specific connectors with ETL capabilities

**Processing Layer:**
- **Three Processing Engines**: Independent services on separate ports with direct QuestDB access

**Storage Layer:**
- **QuestDB**: All trading data with time-series optimization and real-time query capabilities

**Output Layer:**
- **Message Queue**: Alerts and notifications distributed to external systems

**Data Flow Process:**
1. **Data Ingestion**: Platforms → Plugins → Direct QuestDB writes with source tags
2. **Real-time Processing**: Engines independently query QuestDB using LATEST BY for current state
3. **Alert Distribution**: Violations and patterns sent to message queue
4. **Risk Updates**: Risk score changes published to message queue

### Configuration Update Flow

```mermaid
sequenceDiagram
    participant CLIENT as API Client
    participant API as REST API
    participant VAL as Validator
    participant DB as Database
    participant HOT as Hot Reload Manager
    participant VE as Violation Engine
    participant RSE as Risk Scoring Engine
    participant WS as WebSocket
    
    par Violation Rules Update
        CLIENT->>API: PUT /brokers/{id}/violation-rules
        API->>VAL: Validate Violation Config
        VAL->>VAL: Check Plugin Availability
        VAL->>VAL: Validate Thresholds
        VAL->>DB: Store Violation Rules
        DB->>HOT: Trigger VE Reload
        HOT->>VE: Apply Violation Config
    and Risk Scoring Update
        CLIENT->>API: PUT /brokers/{id}/risk-scoring  
        API->>VAL: Validate Risk Config
        VAL->>VAL: Check Weights Sum = 100%
        VAL->>VAL: Validate Factor Params
        VAL->>DB: Store Risk Factors
        DB->>HOT: Trigger RSE Reload
        HOT->>RSE: Apply Risk Weights
    end
    
    HOT->>WS: Notify Configuration Applied
    API-->>CLIENT: 200 OK + changes_applied_at
    
    Note over HOT: Hot-reload applies to specific<br/>engine without service restart
```

## Summary

### Core System Architecture

**Anti-Abuse System** is a multi-tenant trading monitoring platform with four main components:

1. **Self-Contained Data Source Plugins**: Independent plugins with built-in ETL that directly write to QuestDB without intermediate services

2. **Source-Tagged QuestDB Storage**: All data stored in a single time-series database with source identification enabling source-specific processing and real-time queries

3. **Three Independent Processing Engines**: 
   - Violation Detection Engine (Port 8001) - real-time binary alerts with source-specific thresholds
   - Risk Scoring Engine (Port 8002) - multi-source risk assessment with reliability weighting
   - Pattern Detection Engine (Port 8003) - complex pattern analysis across data sources

4. **Detection Plugin Libraries**: Shared risk analysis algorithms (daily_loss_detector.so, correlation_detector.so, etc.) used by all processing engines with source-specific configurations

**Key Benefits:**
- **Direct QuestDB Access**: Data Source Plugins write directly to QuestDB
- **Plugin Independence**: Each Data Source Plugin operates independently with its own ETL lifecycle and error handling
- **Source-Aware Processing**: Different risk rules and reliability weighting based on data source
- **Multi-Tenant Isolation**: Complete separation of data and configurations per broker with source-specific rules
- **Multi-Source Risk Scoring**: Aggregated risk calculations with confidence levels based on source reliability
- **Fault Isolation**: Plugin failures don't affect other data sources or processing engines