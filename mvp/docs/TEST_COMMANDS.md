# ETL Pipeline Testing Commands

## 1. Start Infrastructure
```bash
cd path/to/anti-abuse-system/mvp

# Stop all containers and clean volumes
docker-compose down
docker volume rm test-etl_questdb_data test-etl_mt4_data

# Start databases
docker-compose up -d mt4-mysql questdb

# Wait for databases to initialize
sleep 30
```

## 2. Create MySQL Tables for CSV Import

### Drop and Recreate MySQL Tables Based on CSV Structure
```bash
# Connect to MySQL and recreate tables
docker exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB;

SET FOREIGN_KEY_CHECKS = 0;
-- Drop existing tables
DROP TABLE IF EXISTS MT4_TRADES;
DROP TABLE IF EXISTS MT4_USERS;
DROP TABLE IF EXISTS MT4_PRICES;
DROP TABLE IF EXISTS MT4_DAILY;
DROP TABLE IF EXISTS MT4_CONFIG;

-- Create MT4_TRADES table matching CSV structure
CREATE TABLE MT4_TRADES (
    TICKET BIGINT PRIMARY KEY,
    LOGIN INT NOT NULL,
    SYMBOL VARCHAR(32),
    DIGITS INT,
    CMD INT,
    VOLUME DOUBLE,
    OPEN_TIME DATETIME,
    OPEN_PRICE DOUBLE,
    SL DOUBLE,
    TP DOUBLE,
    CLOSE_TIME DATETIME,
    EXPIRATION DATETIME,
    REASON INT,
    CONV_RATE1 DOUBLE,
    CONV_RATE2 DOUBLE,
    COMMISSION DOUBLE,
    COMMISSION_AGENT DOUBLE,
    SWAPS DOUBLE,
    CLOSE_PRICE DOUBLE,
    PROFIT DOUBLE,
    TAXES DOUBLE,
    COMMENT VARCHAR(128),
    INTERNAL_ID BIGINT,
    MARGIN_RATE DOUBLE,
    TIMESTAMP BIGINT,
    MAGIC BIGINT,
    GW_VOLUME DOUBLE,
    GW_OPEN_PRICE DOUBLE,
    GW_CLOSE_PRICE DOUBLE,
    MODIFY_TIME DATETIME,
    INDEX idx_login (LOGIN),
    INDEX idx_symbol (SYMBOL),
    INDEX idx_open_time (OPEN_TIME),
    INDEX idx_close_time (CLOSE_TIME)
);

-- Create MT4_USERS table matching CSV structure
CREATE TABLE MT4_USERS (
    LOGIN INT PRIMARY KEY,
    GROUP_NAME VARCHAR(64),
    ENABLE TINYINT(1),
    ENABLE_CHANGE_PASS TINYINT(1),
    ENABLE_READONLY TINYINT(1),
    ENABLE_OTP TINYINT(1),
    PASSWORD_PHONE VARCHAR(32),
    NAME VARCHAR(128),
    COUNTRY VARCHAR(64),
    CITY VARCHAR(64),
    STATE VARCHAR(64),
    ZIPCODE VARCHAR(16),
    ADDRESS VARCHAR(256),
    LEAD_SOURCE VARCHAR(64),
    PHONE VARCHAR(32),
    EMAIL VARCHAR(128),
    COMMENT VARCHAR(256),
    ID VARCHAR(32),
    STATUS VARCHAR(32),
    REGDATE DATETIME,
    LASTDATE DATETIME,
    LEVERAGE INT,
    AGENT_ACCOUNT INT,
    TIMESTAMP BIGINT,
    BALANCE DOUBLE,
    PREVMONTHBALANCE DOUBLE,
    PREVBALANCE DOUBLE,
    CREDIT DOUBLE,
    INTERESTRATE DOUBLE,
    TAXES DOUBLE,
    SEND_REPORTS TINYINT(1),
    MQID BIGINT,
    USER_COLOR BIGINT,
    EQUITY DOUBLE,
    MARGIN DOUBLE,
    MARGIN_LEVEL DOUBLE,
    MARGIN_FREE DOUBLE,
    CURRENCY VARCHAR(8),
    API_DATA VARCHAR(256),
    MODIFY_TIME DATETIME
);

-- Create MT4_PRICES table matching CSV structure
CREATE TABLE MT4_PRICES (
    ID INT AUTO_INCREMENT PRIMARY KEY,
    SYMBOL VARCHAR(32) NOT NULL,
    TIME DATETIME NOT NULL,
    BID DOUBLE,
    ASK DOUBLE,
    LOW DOUBLE,
    HIGH DOUBLE,
    DIRECTION INT,
    DIGITS INT,
    SPREAD DOUBLE,
    MODIFY_TIME DATETIME,
    INDEX idx_symbol (SYMBOL),
    INDEX idx_time (TIME)
);

-- Create MT4_DAILY table matching CSV structure
CREATE TABLE MT4_DAILY (
    ID INT AUTO_INCREMENT PRIMARY KEY,
    LOGIN INT NOT NULL,
    TIME DATETIME NOT NULL,
    GROUP_NAME VARCHAR(64),
    BANK VARCHAR(64),
    BALANCE_PREV DOUBLE,
    BALANCE DOUBLE,
    DEPOSIT DOUBLE,
    CREDIT DOUBLE,
    PROFIT_CLOSED DOUBLE,
    PROFIT DOUBLE,
    EQUITY DOUBLE,
    MARGIN DOUBLE,
    MARGIN_FREE DOUBLE,
    MODIFY_TIME DATETIME,
    INDEX idx_login (LOGIN),
    INDEX idx_time (TIME)
);

-- Create MT4_CONFIG table matching CSV structure
CREATE TABLE MT4_CONFIG (
    ID INT AUTO_INCREMENT PRIMARY KEY,
    CONFIG VARCHAR(128) NOT NULL UNIQUE,
    VALUE_INT BIGINT,
    VALUE_STR TEXT
);

-- Add foreign key constraints
ALTER TABLE MT4_TRADES ADD CONSTRAINT FK_trades_login FOREIGN KEY (LOGIN) REFERENCES MT4_USERS(LOGIN);
ALTER TABLE MT4_DAILY ADD CONSTRAINT FK_daily_login FOREIGN KEY (LOGIN) REFERENCES MT4_USERS(LOGIN);
"
```

### Grant FILE privileges for CSV import
```bash
docker exec -e MYSQL_PWD=changeme_root_password mt4-mysql mysql -u root -e "
GRANT FILE ON *.* TO 'mt4_user'@'%'; 
FLUSH PRIVILEGES;
"
```

## 3. Import CSV Data to MySQL

### Import all CSV files
```bash
Крок 1: Спочатку імпортуємо MT4_USERS

docker exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB;
LOAD DATA INFILE '/var/lib/mysql-files/MT4_USERS.csv'
INTO TABLE MT4_USERS
FIELDS TERMINATED BY ','
ENCLOSED BY '\"'
LINES TERMINATED BY '\n'
IGNORE 1 ROWS
(LOGIN,@group,ENABLE,ENABLE_CHANGE_PASS,ENABLE_READONLY,ENABLE_OTP,PASSWORD_PHONE,NAME,COUNTRY,CITY,STATE,ZIPCODE,ADDRESS,LEAD_SOURCE,PHONE,EMAIL,COMMENT,ID,STATUS,REGDATE,LASTDATE,LEVERAGE,AGENT_ACCOUNT,TIMESTAMP,BALANCE,PREVMONTHBALANCE,PREVBALANCE,CREDIT,INTERESTRATE,TAXES,SEND_REPORTS,MQID,USER_COLOR,EQUITY,MARGIN,
MARGIN_LEVEL,MARGIN_FREE,CURRENCY,API_DATA,MODIFY_TIME)
SET GROUP_NAME = @group;
"

Крок 2: Потім імпортуємо MT4_TRADES

docker exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB;
LOAD DATA INFILE '/var/lib/mysql-files/MT4_TRADES.csv'
INTO TABLE MT4_TRADES
FIELDS TERMINATED BY ','
ENCLOSED BY '\"'
LINES TERMINATED BY '\n'
IGNORE 1 ROWS;
"

Крок 3: Імпорт решти таблиць

# MT4_PRICES
docker exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB;
LOAD DATA INFILE '/var/lib/mysql-files/MT4_PRICES.csv'
INTO TABLE MT4_PRICES
FIELDS TERMINATED BY ','
ENCLOSED BY '\"'
LINES TERMINATED BY '\n'
IGNORE 1 ROWS
(SYMBOL,TIME,BID,ASK,LOW,HIGH,DIRECTION,DIGITS,SPREAD,MODIFY_TIME);
"

# MT4_DAILY
docker exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB;
LOAD DATA INFILE '/var/lib/mysql-files/MT4_DAILY.csv'
INTO TABLE MT4_DAILY
FIELDS TERMINATED BY ','
ENCLOSED BY '\"'
LINES TERMINATED BY '\n'
IGNORE 1 ROWS
(LOGIN,TIME,@group,BANK,BALANCE_PREV,BALANCE,DEPOSIT,CREDIT,PROFIT_CLOSED,PROFIT
,EQUITY,MARGIN,MARGIN_FREE,MODIFY_TIME)
SET GROUP_NAME = @group;
"

# MT4_CONFIG
docker exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB;
LOAD DATA INFILE '/var/lib/mysql-files/MT4_CONFIG.csv'
INTO TABLE MT4_CONFIG
FIELDS TERMINATED BY ','
ENCLOSED BY '\"'
LINES TERMINATED BY '\n'
IGNORE 1 ROWS;
"
```

### Verify Import Success
```bash
# Check data counts in MySQL
docker exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB; 
SELECT 'USERS' as table_name, COUNT(*) as count FROM MT4_USERS 
UNION SELECT 'TRADES', COUNT(*) FROM MT4_TRADES 
UNION SELECT 'PRICES', COUNT(*) FROM MT4_PRICES 
UNION SELECT 'DAILY', COUNT(*) FROM MT4_DAILY 
UNION SELECT 'CONFIG', COUNT(*) FROM MT4_CONFIG;
"
```

## 4. Initialize QuestDB with UPSERT Tables

### Create QuestDB Tables
```bash
# ⚠️ IMPORTANT: If tables already exist, drop and recreate them
curl -G "http://localhost:9000/exec" --data-urlencode "query=DROP TABLE IF EXISTS trades;"
curl -G "http://localhost:9000/exec" --data-urlencode "query=DROP TABLE IF EXISTS users;"
curl -G "http://localhost:9000/exec" --data-urlencode "query=DROP TABLE IF EXISTS prices;"
curl -G "http://localhost:9000/exec" --data-urlencode "query=DROP TABLE IF EXISTS daily;"
curl -G "http://localhost:9000/exec" --data-urlencode "query=DROP TABLE IF EXISTS config;"

# Create TRADES table with UPSERT on (ts, ticket)
# NOTE: ticket is now a FIELD, not a TAG, to avoid cast errors
curl -G "http://localhost:9000/exec" --data-urlencode "query=CREATE TABLE trades (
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
) TIMESTAMP(ts) PARTITION BY DAY WAL DEDUP UPSERT KEYS(ts, ticket);"

# Create USERS table with UPSERT on (ts, login)
curl -G "http://localhost:9000/exec" --data-urlencode "query=CREATE TABLE users (
    login LONG, 
    group_name SYMBOL, 
    country SYMBOL, 
    name STRING, 
    processed_at TIMESTAMP, 
    ts TIMESTAMP
) TIMESTAMP(ts) PARTITION BY DAY WAL DEDUP UPSERT KEYS(ts, login);"

# Create PRICES table with UPSERT on (ts, symbol)
curl -G "http://localhost:9000/exec" --data-urlencode "query=CREATE TABLE prices (
    symbol SYMBOL, 
    open DOUBLE, 
    high DOUBLE, 
    low DOUBLE, 
    close DOUBLE, 
    volume LONG, 
    processed_at TIMESTAMP, 
    ts TIMESTAMP
) TIMESTAMP(ts) PARTITION BY DAY WAL DEDUP UPSERT KEYS(ts, symbol);"

# Create DAILY table with UPSERT on (ts, login, symbol)
curl -G "http://localhost:9000/exec" --data-urlencode "query=CREATE TABLE daily (
    login LONG, 
    symbol SYMBOL, 
    balance DOUBLE, 
    equity DOUBLE, 
    processed_at TIMESTAMP, 
    ts TIMESTAMP
) TIMESTAMP(ts) PARTITION BY DAY WAL DEDUP UPSERT KEYS(ts, login, symbol);"

# Create CONFIG table with UPSERT on (ts, parameter_name)
curl -G "http://localhost:9000/exec" --data-urlencode "query=CREATE TABLE config (
    parameter_name SYMBOL, 
    parameter_value STRING, 
    description STRING, 
    processed_at TIMESTAMP, 
    ts TIMESTAMP
) TIMESTAMP(ts) PARTITION BY DAY WAL DEDUP UPSERT KEYS(ts, parameter_name);"
```

### Verify QuestDB Tables
```bash
# Check all tables exist
curl -G "http://localhost:9000/exec" --data-urlencode "query=SHOW TABLES;"

# Verify table schemas
curl -G "http://localhost:9000/exec" --data-urlencode "query=SHOW COLUMNS FROM trades;"
curl -G "http://localhost:9000/exec" --data-urlencode "query=SHOW COLUMNS FROM users;"
```

## 5. Test ETL Pipeline

### First ETL Run
```bash
# Run ETL pipeline first time
docker-compose run --rm etl-pipeline

# Check data counts after first run
curl -G "http://localhost:9000/exec" --data-urlencode "query=SELECT count(*) FROM users;" | jq -r '.dataset[0][0]'
curl -G "http://localhost:9000/exec" --data-urlencode "query=SELECT count(*) FROM trades;" | jq -r '.dataset[0][0]'
```

### Second ETL Run (Test UPSERT)
```bash
# Run ETL pipeline second time
docker-compose run --rm etl-pipeline

# Check data counts after second run - should be the same (no duplicates)
curl -G "http://localhost:9000/exec" --data-urlencode "query=SELECT count(*) FROM users;" | jq -r '.dataset[0][0]'
curl -G "http://localhost:9000/exec" --data-urlencode "query=SELECT count(*) FROM trades;" | jq -r '.dataset[0][0]'
```

## 6. QuestDB Web Console
```bash
# Open QuestDB web console
open http://localhost:9000

# Sample queries to run:
# SELECT count(*) FROM trades;
# SELECT count(*) FROM users;
# SELECT * FROM trades LIMIT 5;
```

## Automated Script

Create and run the complete setup:
```bash
# Make the script executable
chmod +x ./reset_and_import_mysql.sh

# Run the complete import process
./reset_and_import_mysql.sh
```

## Expected Results

### ✅ Success Indicators:
1. **MySQL Import**: All CSV files imported without errors
2. **QuestDB Tables**: Tables created with UPSERT keys
3. **ETL Pipeline**: Data flows from MySQL to QuestDB
4. **No Duplicates**: Multiple ETL runs show same record counts

### ❌ Common Issues:
1. **CSV Format Errors**: Check BOM characters (﻿) at start of files
2. **Date Format Issues**: Invalid dates like `1970-01-01 00:00:00`
3. **Permission Errors**: FILE privilege needed for LOAD DATA INFILE
4. **Character Encoding**: Use UTF-8 for CSV files