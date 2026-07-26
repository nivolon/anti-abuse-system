CREATE TABLE accounts_unified (
    timestamp TIMESTAMP,
    broker_id SYMBOL CAPACITY 256 CACHE,
    source_type SYMBOL CAPACITY 32 CACHE,
    source_reliability DOUBLE,
    
    -- Unified account fields
    account_id SYMBOL CAPACITY 256 CACHE,
    balance DOUBLE,
    equity DOUBLE,
    margin DOUBLE,
    margin_level DOUBLE,
    free_margin DOUBLE,
    leverage INT,
    currency SYMBOL CAPACITY 8 CACHE,
    
    -- Trading statistics
    open_positions INT,
    daily_pnl DOUBLE,
    total_trades_today INT,
    last_trade_time TIMESTAMP,
    
    -- Platform-specific account data as JSON
    platform_metadata STRING,
    
    -- Last update tracking
    last_update_time TIMESTAMP
) TIMESTAMP(timestamp) PARTITION BY DAY WAL
DEDUP UPSERT KEYS(timestamp, account_id, broker_id);