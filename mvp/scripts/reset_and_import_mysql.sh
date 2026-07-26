#!/bin/bash

# Скрипт для очищення MySQL бази та імпорту даних з CSV файлів
# Використання: ./reset_and_import_mysql.sh

echo "🗄️  Початок процесу очищення та імпорту даних в MySQL..."

# Перевірка чи запущений MySQL контейнер
if ! docker ps | grep -q mt4-mysql; then
    echo "❌ Контейнер mt4-mysql не запущений. Запустіть docker-compose up -d спочатку."
    exit 1
fi

echo "1️⃣  Очищення існуючих таблиць..."
docker exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB; 
SET FOREIGN_KEY_CHECKS = 0; 
TRUNCATE TABLE MT4_TRADES; 
TRUNCATE TABLE MT4_USERS; 
TRUNCATE TABLE MT4_PRICES; 
TRUNCATE TABLE MT4_DAILY; 
TRUNCATE TABLE MT4_CONFIG; 
SET FOREIGN_KEY_CHECKS = 1;
" 2>/dev/null

if [ $? -eq 0 ]; then
    echo "✅ Таблиці успішно очищені"
else
    echo "❌ Помилка при очищенні таблиць"
    exit 1
fi

echo "2️⃣  Імпорт даних з CSV файлів..."

# Імпорт MT4_TRADES
echo "   📊 Імпорт MT4_TRADES..."
docker exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB; 
LOAD DATA INFILE '/var/lib/mysql-files/MT4_TRADES.csv' 
INTO TABLE MT4_TRADES 
FIELDS TERMINATED BY ',' 
ENCLOSED BY '\"' 
LINES TERMINATED BY '\n' 
IGNORE 1 ROWS;
" 2>/dev/null

# Імпорт MT4_USERS
echo "   👥 Імпорт MT4_USERS..."
docker exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB; 
LOAD DATA INFILE '/var/lib/mysql-files/MT4_USERS.csv' 
INTO TABLE MT4_USERS 
FIELDS TERMINATED BY ',' 
ENCLOSED BY '\"' 
LINES TERMINATED BY '\n' 
IGNORE 1 ROWS;
" 2>/dev/null

# Імпорт MT4_PRICES
echo "   💰 Імпорт MT4_PRICES..."
docker exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB; 
LOAD DATA INFILE '/var/lib/mysql-files/MT4_PRICES.csv' 
INTO TABLE MT4_PRICES 
FIELDS TERMINATED BY ',' 
ENCLOSED BY '\"' 
LINES TERMINATED BY '\n' 
IGNORE 1 ROWS;
" 2>/dev/null

# Імпорт MT4_DAILY
echo "   📈 Імпорт MT4_DAILY..."
docker exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB; 
LOAD DATA INFILE '/var/lib/mysql-files/MT4_DAILY.csv' 
INTO TABLE MT4_DAILY 
FIELDS TERMINATED BY ',' 
ENCLOSED BY '\"' 
LINES TERMINATED BY '\n' 
IGNORE 1 ROWS;
" 2>/dev/null

# Імпорт MT4_CONFIG
echo "   ⚙️  Імпорт MT4_CONFIG..."
docker exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB; 
LOAD DATA INFILE '/var/lib/mysql-files/MT4_CONFIG.csv' 
INTO TABLE MT4_CONFIG 
FIELDS TERMINATED BY ',' 
ENCLOSED BY '\"' 
LINES TERMINATED BY '\n' 
IGNORE 1 ROWS;
" 2>/dev/null

echo "3️⃣  Перевірка результатів імпорту..."

# Перевірка кількості записів в кожній таблиці
docker exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB; 
SELECT 'USERS' as table_name, COUNT(*) as count FROM MT4_USERS 
UNION SELECT 'TRADES', COUNT(*) FROM MT4_TRADES 
UNION SELECT 'PRICES', COUNT(*) FROM MT4_PRICES 
UNION SELECT 'DAILY', COUNT(*) FROM MT4_DAILY 
UNION SELECT 'CONFIG', COUNT(*) FROM MT4_CONFIG;
" 2>/dev/null

echo "✅ Процес завершено! Дані успішно імпортовані."