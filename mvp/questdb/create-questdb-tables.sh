#!/bin/bash

echo "Creating QuestDB tables..."

# Drop existing tables
echo "Dropping existing tables..."
curl -G "http://localhost:9000/exec" --data-urlencode "query=DROP TABLE IF EXISTS trades;"
curl -G "http://localhost:9000/exec" --data-urlencode "query=DROP TABLE IF EXISTS users;"
curl -G "http://localhost:9000/exec" --data-urlencode "query=DROP TABLE IF EXISTS prices;"
curl -G "http://localhost:9000/exec" --data-urlencode "query=DROP TABLE IF EXISTS daily;"
curl -G "http://localhost:9000/exec" --data-urlencode "query=DROP TABLE IF EXISTS config;"

# Create tables
echo "Creating trades table..."
curl -G "http://localhost:9000/exec" --data-urlencode "query=$(cat questdb-trades.sql)"

echo "Creating users table..."
curl -G "http://localhost:9000/exec" --data-urlencode "query=$(cat questdb-users.sql)"

echo "Creating prices table..."
curl -G "http://localhost:9000/exec" --data-urlencode "query=$(cat questdb-prices.sql)"

echo "Creating daily table..."
curl -G "http://localhost:9000/exec" --data-urlencode "query=$(cat questdb-daily.sql)"

echo "Creating config table..."
curl -G "http://localhost:9000/exec" --data-urlencode "query=$(cat questdb-config.sql)"

echo "Verifying tables..."
curl -G "http://localhost:9000/exec" --data-urlencode "query=SHOW TABLES;"