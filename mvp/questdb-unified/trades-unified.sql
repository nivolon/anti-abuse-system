CREATE TABLE trades_unified (
    timestamp TIMESTAMP,
    broker_id SYMBOL CAPACITY 256 CACHE,
    source_type SYMBOL CAPACITY 32 CACHE,
    source_reliability DOUBLE,
    
    -- Unified fields (common across all platforms)
    account_id SYMBOL CAPACITY 256 CACHE,
    trade_id SYMBOL CAPACITY 256 CACHE,
    symbol SYMBOL CAPACITY 128 CACHE,
    trade_type SYMBOL CAPACITY 8 CACHE,
    volume DOUBLE,
    open_price DOUBLE,
    close_price DOUBLE,
    open_time TIMESTAMP,
    close_time TIMESTAMP,
    profit DOUBLE,
    commission DOUBLE,
    swap DOUBLE,
    
    -- Platform-specific data as JSON
    platform_metadata STRING,
    
    -- ETL processing fields
    processed_at TIMESTAMP,
    etl_source_id SYMBOL CAPACITY 64 CACHE
) TIMESTAMP(timestamp) PARTITION BY DAY WAL
DEDUP UPSERT KEYS(timestamp, trade_id, broker_id);