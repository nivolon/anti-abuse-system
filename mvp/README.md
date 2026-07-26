# ETL Pipeline Deployment (MVP)

Reference deployment for the MT4 → QuestDB ETL pipeline: MySQL (MT4 source), the compiled
ETL binary produced by [`udpe-builder`](../builder/udpe-builder), and QuestDB (analytical store).

> Sample data is intentionally **not included** in this repository (see below).

## Quick Start

1. **Build the ETL binary** using `udpe-builder` (see [builder/udpe-builder](../builder/udpe-builder)),
   or point `docker-compose.yml` at your own `etl-pipeline` image.

2. **Provide CSV data** (schema only — no data is shipped with this repo):
   ```bash
   mkdir csv-data
   # Place your own MT4-format CSV exports here:
   #   MT4_USERS.csv, MT4_TRADES.csv, MT4_PRICES.csv, MT4_DAILY.csv, MT4_CONFIG.csv
   ```

## Manual Setup Steps

### 1. Start Infrastructure
```bash
docker compose up -d mt4-mysql questdb
```

### 2. Create MySQL Tables
```bash
docker compose exec -T -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user < mysql/mysql-schema.sql
```

### Grant FILE privileges for CSV import
```bash
docker exec -e MYSQL_PWD=changeme_root_password mt4-mysql mysql -u root -e "
GRANT FILE ON *.* TO 'mt4_user'@'%';
FLUSH PRIVILEGES;
"
```

### 3. Import CSV Data (if available)
```bash
# Place CSV files in csv-data/ directory first

# Method 1: Safe import with error handling
docker compose exec -T -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user < mysql/import-csv-safe.sql

# Method 2: Simple import (if CSV format is perfect)
docker compose exec -T -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB;
SET FOREIGN_KEY_CHECKS = 0;
SET sql_mode = '';

LOAD DATA INFILE '/var/lib/mysql-files/MT4_TRADES.csv'
INTO TABLE MT4_TRADES
FIELDS TERMINATED BY ',' ENCLOSED BY '\"' LINES TERMINATED BY '\n'
IGNORE 1 ROWS;

SET FOREIGN_KEY_CHECKS = 1;
"

# Verify import
docker compose exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB;
SELECT 'USERS' as table_name, COUNT(*) as count FROM MT4_USERS
UNION SELECT 'TRADES', COUNT(*) FROM MT4_TRADES
UNION SELECT 'PRICES', COUNT(*) FROM MT4_PRICES
UNION SELECT 'DAILY', COUNT(*) FROM MT4_DAILY
UNION SELECT 'CONFIG', COUNT(*) FROM MT4_CONFIG;
"
```

### 4. Create QuestDB Tables
```bash
# Per-source tables
for f in questdb/*.sql; do
  curl -G "http://localhost:9000/exec" --data-urlencode "query=$(cat "$f")"
done

# Unified (multi-source) tables
for f in questdb-unified/*.sql; do
  curl -G "http://localhost:9000/exec" --data-urlencode "query=$(cat "$f")"
done
```

### 5. Start ETL Pipeline
```bash
docker compose up -d etl-pipeline
```

## Monitoring

- **View logs**: `docker compose logs -f etl-pipeline`
- **Check status**: `docker compose ps`

## Management

- **Stop all**: `docker compose down`
- **Restart ETL**: `docker compose restart etl-pipeline`
- **Reset & re-import CSVs**: `./scripts/reset_and_import_mysql.sh`

## Access Points

- QuestDB Web Console: http://localhost:9000
- MySQL: localhost:3306
- QuestDB InfluxDB Line Protocol: localhost:9009

## Known Limitations

- **`etl-pipeline` has no buildable source in this repo.** `docker-compose.yml` expects
  a pre-built `etl-pipeline:latest` image. `udpe-builder` can generate a `main.cpp` for
  it, but the generator's YAML→config binding is an explicit `TODO`
  (`builder/udpe-builder/src/main_generator.cpp`): the generated code references config
  types (e.g. `UdpeMt4ExtractorConfig`) and a `udpe-normalize-transform` component that
  don't exist in the real component headers, so it won't compile as-is. Either supply
  your own working image or treat the generated output as a scaffold, not a finished
  binary.
- **No detection engines run here.** The violation / risk-scoring / pattern-detection
  engines described in [docs/detectors.md](../docs/detectors.md) are architecture-only
  — this MVP only exercises the extract→load path (MT4 → QuestDB).
- **Only the infra layer is verified end-to-end.** MySQL and QuestDB coming up and
  accepting schema (`mysql-schema.sql`, `questdb/*.sql`, `questdb-unified/*.sql`) has
  been tested; there is no automated test that runs `etl-pipeline` itself against real
  data.

## File Structure
```
mvp/
├── README.md                    # This file
├── docker-compose.yml           # Main orchestration
├── mysql/
│   ├── mysql-schema.sql         # MySQL tables creation
│   └── import-csv-safe.sql      # Safe CSV import
├── questdb/                     # Per-source QuestDB tables
├── questdb-unified/             # Unified multi-source QuestDB tables
├── scripts/
│   └── reset_and_import_mysql.sh
├── docs/
│   ├── MYSQL_ETL_COMMANDS.md
│   └── TEST_COMMANDS.md
└── csv-data/                    # Not included — provide your own MT4-format exports
    ├── MT4_USERS.csv
    ├── MT4_TRADES.csv
    ├── MT4_PRICES.csv
    ├── MT4_DAILY.csv
    └── MT4_CONFIG.csv
```
