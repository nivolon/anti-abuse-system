CREATE TABLE IF NOT EXISTS daily (
    login LONG,
    symbol SYMBOL,
    balance DOUBLE,
    equity DOUBLE,
    processed_at TIMESTAMP,
    ts TIMESTAMP
) TIMESTAMP(ts) PARTITION BY DAY WAL DEDUP UPSERT KEYS(ts, login, symbol);