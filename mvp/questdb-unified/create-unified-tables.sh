#!/bin/bash

echo "Creating QuestDB Unified Multi-Source Tables..."

# Drop existing tables
echo "Dropping existing unified tables..."
curl -G "http://localhost:9000/exec" --data-urlencode "query=DROP TABLE IF EXISTS trades_unified;"
curl -G "http://localhost:9000/exec" --data-urlencode "query=DROP TABLE IF EXISTS accounts_unified;"

# Create unified tables
echo "Creating trades_unified table..."
curl -G "http://localhost:9000/exec" --data-urlencode "query=$(cat trades-unified.sql)"

echo "Creating accounts_unified table..."
curl -G "http://localhost:9000/exec" --data-urlencode "query=$(cat accounts-unified.sql)"

# Create indexes for optimization
echo "Creating indexes for multi-source queries..."
curl -G "http://localhost:9000/exec" --data-urlencode "query=CREATE INDEX idx_trades_broker_account_source ON trades_unified (broker_id, account_id, source_type);"
curl -G "http://localhost:9000/exec" --data-urlencode "query=CREATE INDEX idx_accounts_broker_account_source ON accounts_unified (broker_id, account_id, source_type);"
curl -G "http://localhost:9000/exec" --data-urlencode "query=CREATE INDEX idx_accounts_latest ON accounts_unified (broker_id, account_id, timestamp);"

echo "Verifying unified tables..."
curl -G "http://localhost:9000/exec" --data-urlencode "query=SHOW TABLES;" | jq -r '.dataset[][]' | grep -E "(trades_unified|accounts_unified)"

echo ""
echo "Multi-source schema created successfully!"
echo "Tables: trades_unified, accounts_unified"
echo "Ready for MT4, MT5, cTrader, DXTrade, and other platform data!"