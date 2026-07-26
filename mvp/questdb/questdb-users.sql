CREATE TABLE IF NOT EXISTS users (
    login LONG,
    group_name SYMBOL,
    country SYMBOL,
    name STRING,
    processed_at TIMESTAMP,
    ts TIMESTAMP
) TIMESTAMP(ts) PARTITION BY DAY WAL DEDUP UPSERT KEYS(ts, login);