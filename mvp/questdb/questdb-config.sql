CREATE TABLE IF NOT EXISTS config (
    parameter_name SYMBOL,
    parameter_value STRING,
    description STRING,
    processed_at TIMESTAMP,
    ts TIMESTAMP
) TIMESTAMP(ts) PARTITION BY DAY WAL DEDUP UPSERT KEYS(ts, parameter_name);