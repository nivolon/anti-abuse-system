# Anti-Abuse System - Detection Components Overview

## System Overview

The Anti-Abuse Detection System operates with three independent processing engines that work together to provide comprehensive trading risk monitoring:

- **Violation Detection Engine** - Binary rule checking and immediate alerts
- **Risk Scoring Engine** - Weighted risk assessment and scoring  
- **Pattern Detection Engine** - Complex behavioral pattern analysis

All detectors support multi-source data processing (MT4, MT5, cTrader, DXTrade) with source-specific configurations and reliability weighting.

---

# Plugin Architecture Framework

## Unified Plugin Design

Each detector is implemented as a single plugin (.so/.dll) that provides three distinct interfaces for the three processing engines:

### Plugin Interface Structure:
```cpp
class IAntiAbuseDetector {
public:
    // Violation Detection - Binary result (true/false)
    virtual ViolationResult checkViolation(const TradeData& data, const Config& config) = 0;
    
    // Risk Scoring - Numerical value (0-100)
    virtual RiskScore calculateRisk(const TradeData& data, const Config& config) = 0;
    
    // Pattern Detection - Complex pattern analysis
    virtual PatternResult analyzePattern(const TradeData& data, const Config& config) = 0;
};
```

### Plugin Capabilities:
- **Multi-Source Support**: Process data from MT4, MT5, cTrader, DXTrade
- **Configurable Parameters**: Broker-specific and source-specific settings
- **Hot Configuration Reload**: Update parameters without system restart

---

# Engine Processing Architecture

## Violation Detection Engine

**Primary Function:** Real-time binary rule checking and immediate alerting

**Processing Logic:**
- Receives real-time trade data from QuestDB storage
- Invokes `checkViolation()` method for each active detector plugin
- Applies broker-specific and source-specific configuration parameters
- Returns immediate binary results (violation detected/not detected)
- Generates instant alerts to Message Queue system upon violations
- Maintains minimal processing latency for critical real-time monitoring
- Logs all violation events with detailed context information

**Supposed Output Format:**
```json
{
  "violation_detected": true,
  "detector_name": "daily_loss_detector",
  "account_login": 12345,
  "threshold_value": 500.0,
  "actual_value": 750.0,
  "severity_level": "high",
  "data_source": "mt5",
  "detection_timestamp": "2025-01-20T14:30:00Z"
}
```

## Risk Scoring Engine

**Primary Function:** Weighted risk assessment and continuous scoring

**Processing Logic:**
- Collects comprehensive account data from QuestDB for risk calculations
- Invokes `calculateRisk()` method for each configured detector plugin
- Applies individual detector weights based on broker configuration
- Combines multiple risk factors using weighted algorithms
- Calculates final aggregated risk score (0-100 scale)
- Updates risk_scores table in database with new calculations
- Publishes risk score changes to Message Queue for external systems
- Maintains risk score history for trending analysis

**Scoring Methodology:**
- Each detector provides individual risk score (0-100)
- Detector weights are configurable per broker (must sum to 100%)
- Final score = Σ(detector_score × detector_weight)
- Risk levels: Low (0-25), Medium (26-50), High (51-75), Critical (76-100)

**Supposed Output Format:**
```json
{
  "account_login": 12345,
  "total_risk_score": 67.5,
  "risk_level": "high",
  "score_change": +12.3,
  "contributing_factors": [
    {
      "detector": "daily_loss_detector", 
      "individual_score": 85, 
      "weight_percentage": 40,
      "contribution": 34.0
    },
    {
      "detector": "drawdown_detector", 
      "individual_score": 45, 
      "weight_percentage": 35,
      "contribution": 15.75
    }
  ],
  "calculation_timestamp": "2025-01-20T14:30:00Z"
}
```

## Pattern Detection Engine

**Primary Function:** Complex behavioral pattern analysis and correlation detection

**Processing Logic:**
- Analyzes historical trade data for complex behavioral patterns
- Invokes `analyzePattern()` method for each pattern-aware detector plugin
- Processes larger datasets to identify long-term trends and correlations
- Searches for inter-account correlations and suspicious relationships
- Generates pattern-based alerts for sophisticated abuse detection
- Operates with higher latency tolerance for comprehensive analysis
- Maintains pattern history for trend identification and machine learning

**Pattern Analysis Types:**
- **Cross-Account Correlation**: Identify copy-trading networks
- **Temporal Patterns**: Detect systematic timing-based strategies  
- **Behavioral Clusters**: Group similar trading behaviors
- **Anomaly Detection**: Identify deviations from normal patterns
- **Sequence Analysis**: Detect complex multi-step trading strategies

**Supposed Output Format:**
```json
{
  "pattern_detected": true,
  "pattern_type": "cross_account_correlation",
  "detector_name": "correlation_detector",
  "confidence_level": 0.92,
  "affected_accounts": [12345, 67890, 11111],
  "pattern_characteristics": {
    "correlation_coefficient": 0.87,
    "pattern_duration_days": 14,
    "synchronized_trades": 156,
    "pattern_strength": "strong"
  },
  "analysis_period": {
    "start_time": "2025-01-06T00:00:00Z",
    "end_time": "2025-01-20T00:00:00Z"
  },
  "recommended_action": "investigate_accounts"
}
```

---

# Available Detection Plugins

## Recommended Plugin Development Priority:

### Phase 1 - Critical Protection (Immediate)
1. **daily_loss_detector** - Daily loss monitoring
2. **drawdown_detector** - Maximum drawdown tracking
3. **position_size_detector** - Position sizing validation
4. **trading_time_detector** - Trading time restrictions

### Phase 2 - Behavioral Analysis (Short-term)
5. **correlation_detector** - Account correlation analysis
6. **martingale_detector** - Martingale strategy detection
7. **hft_detector** - High-frequency trading monitoring
8. **news_trading_detector** - News event trading analysis

### Phase 3 - Advanced Patterns (Medium-term)
9. **scalping_detector** - Scalping pattern identification
10. **grid_trading_detector** - Grid strategy detection
11. **arbitrage_detector** - Arbitrage activity monitoring
12. **overnight_detector** - Overnight position analysis

### Phase 4 - Compliance & Specialized (Long-term)
13. **swap_detector** - Swap rate exploitation monitoring
14. **balance_anomaly_detector** - Account balance irregularities
15. **symbol_restriction_detector** - Unauthorized instrument trading
16. **max_positions_detector** - Position count limit enforcement
17. **leverage_detector** - Excessive leverage monitoring
18. **slippage_detector** - Abnormal slippage pattern analysis

## Plugin Lifecycle Management:
- **Dynamic Loading**: Plugins loaded at system startup
- **Configuration Injection**: Broker-specific parameters provided at runtime
- **Hot Reloading**: Configuration updates without service interruption
- **Performance Monitoring**: Plugin execution time and resource usage tracking
- **Error Isolation**: Plugin failures don't affect other detectors or system stability