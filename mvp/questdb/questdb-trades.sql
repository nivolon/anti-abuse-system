CREATE TABLE IF NOT EXISTS trades (
    data_source SYMBOL,
    symbol SYMBOL,
    ticket LONG,
    broker_id INT,
    login LONG,
    volume DOUBLE,
    close_time TIMESTAMP,
    close_price DOUBLE,
    processed_at TIMESTAMP,
    ts TIMESTAMP
) TIMESTAMP(ts) PARTITION BY DAY WAL DEDUP UPSERT KEYS(ts, ticket);