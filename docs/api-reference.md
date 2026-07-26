# Anti-Abuse System API Documentation v2.0

## Overview

The Anti-Abuse System v2.0 provides a REST API for managing multi-source trading risk detection across multiple prop firms. The system operates with **source-tagged data architecture** and **three independent processing engines**:

1. **Violation Detection Engine (Port 8001)** - Binary rule checking with source-specific thresholds
2. **Risk Scoring Engine (Port 8002)** - Multi-source risk assessment with reliability weighting  
3. **Pattern Detection Engine (Port 8003)** - Complex pattern analysis across data sources

**Data ingestion** is handled by **Data Source Plugins** that write directly to QuestDB.

**Base URL:** `https://api.anti-abuse.system/v1`  
**Authentication:** API Key via `X-API-Key` header  
**Content Type:** `application/json`

## Authentication

All API requests require a valid API key provided via the `X-API-Key` header.

```http
X-API-Key: your-broker-api-key
Content-Type: application/json
```

## Broker Management

### Create Broker

**POST** `/brokers`

**Request Body:**
```json
{
  "name": "Alpha Prop Trading",
  "contact_email": "admin@example.com",
  "timezone": "UTC"
}
```

**Response:**
```json
{
  "id": 1,
  "name": "Alpha Prop Trading", 
  "api_key": "apk_1a2b3c4d5e6f7g8h",
  "contact_email": "admin@example.com",
  "timezone": "UTC",
  "created_at": "2025-01-15T10:30:00Z"
}
```

### Get Broker Details

**GET** `/brokers/{broker_id}`

**Response:**
```json
{
  "id": 1,
  "name": "Alpha Prop Trading",
  "api_key": "apk_1a2b3c4d5e6f7g8h",
  "contact_email": "admin@example.com",
  "timezone": "UTC",
  "total_accounts": 245,
  "active_data_sources": ["mt4", "mt5"],
  "created_at": "2025-01-15T10:30:00Z"
}
```

## Data Source Management

### Get Broker Data Sources

**GET** `/brokers/{broker_id}/data-sources`

**Response:**
```json
{
  "data_sources": [
    {
      "source_name": "mt4",
      "source_type": "mt4_datasource",
      "is_active": true,
      "reliability_score": 0.9,
      "last_data_received": "2025-01-20T16:45:00Z",
      "accounts_count": 150,
      "config": {
        "connection_string": "DRIVER={SQL Server};SERVER=mt4-server",
        "polling_interval_ms": 200
      }
    },
    {
      "source_name": "mt5", 
      "source_type": "mt5_datasource",
      "is_active": true,
      "reliability_score": 1.0,
      "last_data_received": "2025-01-20T16:45:00Z",
      "accounts_count": 95,
      "config": {
        "api_endpoint": "https://mt5-api.broker.com",
        "polling_interval_ms": 100
      }
    }
  ]
}
```

## Available Detection Plugins

### Get Available Plugins

**GET** `/plugins/available`

**Response:**
```json
{
  "plugins": [
    {
      "name": "daily_loss_detector",
      "description": "Monitors daily profit/loss patterns with source-specific thresholds",
      "version": "2.0.0",
      "supports_multi_source": true,
      "config_parameters": [
        {
          "name": "threshold_amount",
          "type": "decimal",
          "default": 500.0,
          "min": 100.0,
          "max": 10000.0,
          "description": "Loss threshold amount in USD"
        },
        {
          "name": "confidence_multiplier",
          "type": "decimal", 
          "default": 1.0,
          "min": 0.1,
          "max": 1.0,
          "description": "Source reliability adjustment factor"
        }
      ]
    },
    {
      "name": "correlation_detector",
      "description": "Detects trading correlation between accounts across data sources",
      "version": "2.0.0",
      "supports_multi_source": true,
      "config_parameters": [
        {
          "name": "correlation_threshold",
          "type": "decimal",
          "default": 0.75,
          "min": 0.5,
          "max": 1.0,
          "description": "Correlation coefficient threshold"
        },
        {
          "name": "cross_source_analysis",
          "type": "boolean",
          "default": true,
          "description": "Enable correlation analysis across different data sources"
        }
      ]
    }
  ]
}
```

## Source-Specific Violation Rules

### Get Source Violation Rules

**GET** `/brokers/{broker_id}/data-sources/{source_name}/violation-rules`

**Response:**
```json
{
  "source_name": "mt4",
  "source_reliability": 0.9,
  "violation_rules": [
    {
      "rule_id": 25,
      "plugin_name": "daily_loss_detector",
      "is_active": true,
      "source_specific_config": {
        "threshold_amount": 500.0,
        "confidence_multiplier": 0.9,
        "lookback_hours": 24
      },
      "reason": "MT4 data requires adjusted thresholds due to lower precision"
    },
    {
      "rule_id": 26,
      "plugin_name": "correlation_detector", 
      "is_active": false,
      "source_specific_config": {
        "correlation_threshold": 0.85,
        "cross_source_analysis": false
      },
      "reason": "MT4 lacks millisecond precision for accurate correlation"
    }
  ]
}
```

### Update Source Violation Rules

**PUT** `/brokers/{broker_id}/data-sources/{source_name}/violation-rules`

**Request Body:**
```json
{
  "violation_rules": [
    {
      "plugin_name": "daily_loss_detector",
      "is_active": true,
      "source_specific_config": {
        "threshold_amount": 600.0,
        "confidence_multiplier": 0.95,
        "lookback_hours": 24
      }
    },
    {
      "plugin_name": "drawdown_detector",
      "is_active": true,
      "source_specific_config": {
        "max_drawdown_percentage": 12.0,
        "reliability_adjustment": 0.9
      }
    }
  ]
}
```

## Source-Specific Risk Scoring

### Get Source Risk Scoring Configuration

**GET** `/brokers/{broker_id}/data-sources/{source_name}/risk-scoring`

**Response:**
```json
{
  "source_name": "mt5",
  "source_weight_in_final_score": 0.6,
  "risk_factors": [
    {
      "plugin_name": "daily_loss_detector",
      "weight": 40.0,
      "is_active": true,
      "source_specific_config": {
        "threshold_amount": 750.0,
        "reliability_factor": 1.0,
        "lookback_hours": 24
      }
    },
    {
      "plugin_name": "correlation_detector",
      "weight": 35.0,
      "is_active": true,
      "source_specific_config": {
        "correlation_threshold": 0.75,
        "time_precision": "milliseconds",
        "cross_source_analysis": true
      }
    }
  ]
}
```

### Update Source Risk Scoring Configuration

**PUT** `/brokers/{broker_id}/data-sources/{source_name}/risk-scoring`

**Request Body:**
```json
{
  "source_weight_in_final_score": 0.7,
  "risk_factors": [
    {
      "plugin_name": "daily_loss_detector",
      "weight": 45.0,
      "is_active": true,
      "source_specific_config": {
        "threshold_amount": 800.0,
        "reliability_factor": 1.0,
        "institutional_adjustment": false
      }
    },
    {
      "plugin_name": "correlation_detector", 
      "weight": 30.0,
      "is_active": true,
      "source_specific_config": {
        "correlation_threshold": 0.70,
        "cross_source_analysis": true
      }
    }
  ]
}
```

## Account Management

### Get Account Profile

**GET** `/brokers/{broker_id}/accounts/{login}`

**Response:**
```json
{
  "login": 12345,
  "broker_id": 1,
  "account_balance": 10000.00,
  "current_risk_score": 38.5,
  "risk_level": "medium",
  "status": "active",
  "data_sources": ["mt4", "mt5"],
  "primary_data_source": "mt5",
  "last_trade": "2025-01-20T14:30:00Z",
  "total_trades": 1248
}
```

### List Broker Accounts

**GET** `/brokers/{broker_id}/accounts`

**Query Parameters:**
- `data_source` (optional): Filter by data source (mt4, mt5, ctrader)
- `risk_score_min` (optional): Minimum risk score (0-100)
- `risk_score_max` (optional): Maximum risk score (0-100)
- `limit` (optional): Number of results (default: 100)
- `offset` (optional): Pagination offset

**Response:**
```json
{
  "accounts": [
    {
      "login": 12345,
      "account_balance": 10000.00,
      "current_risk_score": 38.5,
      "risk_level": "medium",
      "status": "active",
      "primary_data_source": "mt5",
      "data_sources": ["mt4", "mt5"]
    }
  ],
  "total_count": 245,
  "source_distribution": {
    "mt4": 150,
    "mt5": 95,
    "ctrader": 0
  }
}
```

## Multi-Source Risk Scoring

### Get Multi-Source Account Risk Score

**GET** `/brokers/{broker_id}/accounts/{login}/risk-score`

**Response:**
```json
{
  "login": 12345,
  "aggregated_risk_score": 38.5,
  "risk_level": "medium",
  "confidence_level": 0.92,
  "primary_data_source": "mt5",
  "last_updated": "2025-01-20T16:45:30Z",
  "source_breakdown": {
    "mt4": {
      "risk_score": 45.2,
      "source_weight": 0.3,
      "data_availability": 0.85,
      "reliability_score": 0.9,
      "contributing_factors": [
        {
          "plugin_name": "daily_loss_detector",
          "factor_score": 25.0,
          "confidence_multiplier": 0.9
        }
      ]
    },
    "mt5": {
      "risk_score": 35.8,
      "source_weight": 0.6,
      "data_availability": 0.98,
      "reliability_score": 1.0,
      "contributing_factors": [
        {
          "plugin_name": "daily_loss_detector",
          "factor_score": 18.0,
          "confidence_multiplier": 1.0
        },
        {
          "plugin_name": "correlation_detector", 
          "factor_score": 78.0,
          "confidence_multiplier": 1.0
        }
      ]
    }
  },
  "aggregation_method": "weighted_average",
  "cross_source_analysis": {
    "correlation_detected": false,
    "timing_analysis": "consistent",
    "anomaly_score": 0.15
  }
}
```

## Violations Monitoring

### Get Recent Violations

**GET** `/violations/recent`

**Query Parameters:**
- `broker_id` (optional): Filter by broker
- `data_source` (optional): Filter by data source
- `severity` (optional): Filter by severity level
- `hours` (optional): Time window in hours (default: 24)
- `limit` (optional): Number of results (default: 100)

**Response:**
```json
{
  "violations": [
    {
      "id": 12345,
      "login": 67890,
      "broker_id": 1,
      "plugin_name": "daily_loss_detector",
      "data_source": "mt4",
      "violation_details": {
        "current_value": 750.00,
        "threshold_value": 500.00,
        "account_balance": 9250.00,
        "confidence_multiplier": 0.9,
        "source_reliability": 0.9
      },
      "severity": "high",
      "detected_at": "2025-01-20T14:30:00Z"
    }
  ],
  "total_count": 12,
  "source_distribution": {
    "mt4": 8,
    "mt5": 3,
    "ctrader": 1
  }
}
```

### Get Account Violations

**GET** `/brokers/{broker_id}/accounts/{login}/violations`

**Query Parameters:**
- `days` (optional): Time window in days (default: 30)
- `data_source` (optional): Filter by data source
- `plugin_name` (optional): Filter by plugin

**Response:**
```json
{
  "violations": [
    {
      "id": 12345,
      "plugin_name": "daily_loss_detector",
      "data_source": "mt4",
      "violation_details": {
        "current_value": 750.00,
        "threshold_value": 500.00,
        "source_reliability": 0.9
      },
      "severity": "high",
      "detected_at": "2025-01-20T14:30:00Z"
    }
  ],
  "account_summary": {
    "login": 67890,
    "current_risk_score": 38.5,
    "total_violations": 5,
    "violations_by_source": {
      "mt4": 3,
      "mt5": 2
    }
  }
}
```

## System Health

### Health Check

**GET** `/system/health`

**Response:**
```json
{
  "status": "healthy",
  "uptime_seconds": 86400,
  "version": "2.0.0",
  "engines": {
    "violation_detection_engine": {
      "status": "healthy", 
      "port": 8001,
      "active_rules": 12
    },
    "risk_scoring_engine": {
      "status": "healthy",
      "port": 8002,
      "active_factors": 8
    },
    "pattern_detection_engine": {
      "status": "healthy",
      "port": 8003,
      "active_patterns": 5
    }
  },
  "data_source_plugins": {
    "active_plugins": 4,
    "data_sources_active": 3
  },
  "data_sources": {
    "mt4": {
      "status": "healthy",
      "last_data": "2025-01-20T16:45:00Z",
      "accounts_monitored": 150
    },
    "mt5": {
      "status": "healthy",
      "last_data": "2025-01-20T16:45:00Z", 
      "accounts_monitored": 95
    }
  }
}
```

## Message Queue Events

### Violation Event Schema

```json
{
  "event_type": "violation_detected",
  "broker_id": 1,
  "login": 12345,
  "plugin_name": "daily_loss_detector",
  "data_source": "mt4",
  "violation_data": {
    "current_value": 750.00,
    "threshold_value": 500.00,
    "severity": "high",
    "account_balance": 9250.00,
    "confidence_multiplier": 0.9,
    "source_reliability": 0.9
  },
  "source_specific_config": {
    "threshold_adjustment": "mt4_reliability_factor",
    "confidence_level": 0.85
  },
  "timestamp": "2025-01-20T14:30:00Z"
}
```

### Multi-Source Risk Score Event Schema

```json
{
  "event_type": "multi_source_risk_updated",
  "broker_id": 1,
  "login": 12345,
  "risk_data": {
    "previous_aggregated_score": 35.5,
    "current_aggregated_score": 38.5,
    "score_change": 3.0,
    "risk_level": "medium",
    "primary_data_source": "mt5",
    "confidence_level": 0.92
  },
  "source_breakdown": {
    "mt4": {
      "score": 45.2,
      "weight": 0.3,
      "reliability": 0.9
    },
    "mt5": {
      "score": 35.8,
      "weight": 0.6,
      "reliability": 1.0
    }
  },
  "timestamp": "2025-01-20T16:45:30Z"
}
```

## Error Responses

**Standard Error Format:**
```json
{
  "error": {
    "code": "INVALID_DATA_SOURCE",
    "message": "Data source 'mt6' is not supported for this broker",
    "details": {
      "broker_id": 1,
      "requested_source": "mt6",
      "available_sources": ["mt4", "mt5", "ctrader"]
    }
  }
}
```

**Error Codes:**
- `INVALID_DATA_SOURCE` - Unknown or inactive data source
- `SOURCE_RELIABILITY_LOW` - Data source reliability below threshold
- `MULTI_SOURCE_CONFLICT` - Conflicting data from multiple sources
- `INVALID_REQUEST` - Invalid parameters
- `UNAUTHORIZED` - Invalid API key
- `NOT_FOUND` - Resource not found
- `INTERNAL_ERROR` - System error