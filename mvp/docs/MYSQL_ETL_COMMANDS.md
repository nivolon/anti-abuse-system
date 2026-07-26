# MySQL Data Insertion & ETL Testing Commands

## Підключення до MySQL через Docker

```bash
# Підключення до MySQL через Docker Compose
sudo docker compose exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user MT4_DB

# Або з паролем в команді
sudo docker compose exec mt4-mysql mysql -u mt4_user -pchangeme_password MT4_DB
```

## Перевірка стану таблиць

```bash
# Швидка перевірка кількості записів у всіх таблицях
sudo docker compose exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB; 
SELECT 'USERS' as table_name, COUNT(*) as count FROM MT4_USERS 
UNION SELECT 'TRADES', COUNT(*) FROM MT4_TRADES 
UNION SELECT 'PRICES', COUNT(*) FROM MT4_PRICES 
UNION SELECT 'DAILY', COUNT(*) FROM MT4_DAILY 
UNION SELECT 'CONFIG', COUNT(*) FROM MT4_CONFIG;
"
```

## Додавання тестових даних

### 1. Додавання користувачів (MT4_USERS)

```bash
# Тестовий користувач
sudo docker compose exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB;
INSERT INTO MT4_USERS (LOGIN, GROUP_NAME, NAME, EMAIL, REGDATE, BALANCE, CURRENCY) 
VALUES (12345, 'demo', 'Test User 1', 'test1@example.com', NOW(), 10000.00, 'USD');
"

# Масовий імпорт користувачів
sudo docker compose exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB;
INSERT INTO MT4_USERS (LOGIN, GROUP_NAME, NAME, EMAIL, REGDATE, BALANCE, CURRENCY) VALUES
(10001, 'demo', 'User A', 'usera@test.com', '2024-01-01 10:00:00', 1000, 'USD'),
(10002, 'demo', 'User B', 'userb@test.com', '2024-01-02 11:00:00', 2000, 'USD'),
(10003, 'real', 'User C', 'userc@test.com', '2024-01-03 12:00:00', 3000, 'EUR');
"
```

### 2. Додавання трейдів (MT4_TRADES)

```bash
# Тестові трейди
sudo docker compose exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB;
INSERT INTO MT4_TRADES (TICKET, LOGIN, SYMBOL, CMD, VOLUME, OPEN_TIME, OPEN_PRICE, CLOSE_TIME, CLOSE_PRICE, PROFIT) VALUES
(2001, 10001, 'EURUSD', 0, 0.10, '2024-01-01 09:00:00', 1.0800, '2024-01-01 17:00:00', 1.0850, 50),
(2002, 10001, 'GBPUSD', 1, 0.20, '2024-01-02 10:00:00', 1.2800, '2024-01-02 16:00:00', 1.2750, 100),
(2003, 10002, 'USDJPY', 0, 0.15, '2024-01-03 11:00:00', 150.50, '2024-01-03 18:00:00', 151.00, 75);
"
```

### 3. Додавання цін (MT4_PRICES)

```bash
# Поточні ціни
sudo docker compose exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB;
INSERT INTO MT4_PRICES (SYMBOL, TIME, BID, ASK, LOW, HIGH, SPREAD) VALUES
('EURUSD', NOW(), 1.0845, 1.0847, 1.0840, 1.0850, 0.0002),
('GBPUSD', NOW(), 1.2745, 1.2747, 1.2740, 1.2755, 0.0002),
('USDJPY', NOW(), 150.25, 150.27, 150.20, 150.35, 0.02);
"
```

### 4. Додавання денної статистики (MT4_DAILY)

```bash
sudo docker compose exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB;
INSERT INTO MT4_DAILY (LOGIN, TIME, GROUP_NAME, BALANCE_PREV, BALANCE, PROFIT, EQUITY) VALUES
(10001, '2024-01-01', 'demo', 10000, 10050, 50, 10050),
(10001, '2024-01-02', 'demo', 10050, 10025, -25, 10025),
(10002, '2024-01-01', 'demo', 5000, 5100, 100, 5100);
"
```

### 5. Генерація великої кількості тестових даних

```bash
# Створення процедури для генерації тестових трейдів
sudo docker compose exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB;
DELIMITER //
CREATE PROCEDURE GenerateTestTrades(IN num_trades INT)
BEGIN
    DECLARE i INT DEFAULT 0;
    WHILE i < num_trades DO
        INSERT INTO MT4_TRADES (TICKET, LOGIN, SYMBOL, CMD, VOLUME, OPEN_TIME, OPEN_PRICE, CLOSE_TIME, CLOSE_PRICE, PROFIT)
        VALUES (
            100000 + i,
            10001 + (i % 3),
            CASE (i % 3) WHEN 0 THEN 'EURUSD' WHEN 1 THEN 'GBPUSD' ELSE 'USDJPY' END,
            i % 2,
            0.01 + (i % 100) * 0.01,
            DATE_SUB(NOW(), INTERVAL i MINUTE),
            1.0800 + (i % 100) * 0.0001,
            DATE_SUB(NOW(), INTERVAL (i-60) MINUTE),
            1.0800 + (i % 100) * 0.0001 + 0.001,
            (i % 20) - 10
        );
        SET i = i + 1;
    END WHILE;
END//
DELIMITER ;

# Генерація 1000 тестових трейдів
CALL GenerateTestTrades(1000);
"
```

## ETL Pipeline Testing Commands

### Запуск ETL процесу

```bash
# Запуск всього стеку
sudo docker compose up -d

# Запуск тільки ETL pipeline
sudo docker compose up -d etl-pipeline

# Перезапуск ETL з логами
sudo docker compose restart etl-pipeline && sudo docker compose logs -f etl-pipeline
```

### Моніторинг ETL процесу

```bash
# Перегляд логів ETL
sudo docker compose logs -f etl-pipeline

# Перегляд статусу контейнерів
sudo docker compose ps

# Перегляд використання ресурсів
sudo docker stats etl-pipeline mt4-mysql questdb
```

### Перевірка даних в QuestDB

```bash
# Підключення до QuestDB
curl -G "http://localhost:9000/exec" --data-urlencode "query=SELECT COUNT(*) FROM mt4_trades;"

# Перевірка останніх записів
curl -G "http://localhost:9000/exec" --data-urlencode "query=SELECT * FROM mt4_trades ORDER BY timestamp DESC LIMIT 10;"

# Перевірка всіх таблиць QuestDB
curl -G "http://localhost:9000/exec" --data-urlencode "query=SHOW TABLES;"

# Порівняння кількості записів MySQL vs QuestDB
echo "MySQL counts:"
sudo docker compose exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB; 
SELECT 'USERS' as table_name, COUNT(*) as count FROM MT4_USERS 
UNION SELECT 'TRADES', COUNT(*) FROM MT4_TRADES;
"

echo "QuestDB counts:"
curl -s -G "http://localhost:9000/exec" --data-urlencode "query=SELECT 'mt4_users' as table_name, COUNT(*) as count FROM mt4_users UNION SELECT 'mt4_trades', COUNT(*) FROM mt4_trades;" | jq -r '.dataset[][] | @tsv'
```

### Очищення та перезапуск

```bash
# Очищення MySQL даних
sudo docker compose exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB;
DELETE FROM MT4_TRADES WHERE TICKET >= 100000; 
DELETE FROM MT4_DAILY WHERE LOGIN >= 10001; 
DELETE FROM MT4_PRICES WHERE ID > 0;
DELETE FROM MT4_USERS WHERE LOGIN >= 10001;
"

# Очищення QuestDB даних
curl -G "http://localhost:9000/exec" --data-urlencode "query=TRUNCATE TABLE mt4_trades;"
curl -G "http://localhost:9000/exec" --data-urlencode "query=TRUNCATE TABLE mt4_users;"

# Повний перезапуск з очищенням volumes
sudo docker compose down -v
sudo docker compose up -d
```

### Тестування продуктивності ETL

```bash
# Додавання великої кількості даних і моніторинг ETL
echo "Додаємо 5000 тестових трейдів..."
sudo docker compose exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "
USE MT4_DB;
CALL GenerateTestTrades(5000);
"

# Моніторинг швидкості обробки ETL
echo "Моніторинг передачі даних в QuestDB..."
watch -n 5 'curl -s -G "http://localhost:9000/exec" --data-urlencode "query=SELECT COUNT(*) FROM mt4_trades;" | jq -r ".dataset[0][0]" | xargs -I {} echo "QuestDB trades: {}"'
```

### Налагодження проблем

```bash
# Перевірка підключень в ETL контейнері
sudo docker compose exec etl-pipeline netstat -an | grep 3306  # MySQL
sudo docker compose exec etl-pipeline netstat -an | grep 9009  # QuestDB

# Перевірка змінних середовища ETL
sudo docker compose exec etl-pipeline env | grep -E "(MT4|QUESTDB)"

# Перевірка мережі
sudo docker network ls
sudo docker network inspect deploy_etl_network

# Тестування підключення до MySQL з ETL контейнера
sudo docker compose exec etl-pipeline mysql -h mt4-mysql -u mt4_user -pchangeme_password -e "SELECT 1;"
```

### Швидкі команди для тестування

```bash
# Одна команда для повного циклу тестування
test_etl() {
  echo "1. Очищення даних..."
  sudo docker compose exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "USE MT4_DB; DELETE FROM MT4_TRADES WHERE TICKET >= 2000;"
  curl -s -G "http://localhost:9000/exec" --data-urlencode "query=TRUNCATE TABLE mt4_trades;" > /dev/null
  
  echo "2. Додавання тестових даних..."
  sudo docker compose exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "USE MT4_DB; CALL GenerateTestTrades(100);"
  
  echo "3. Очікування обробки ETL (30 сек)..."
  sleep 30
  
  echo "4. Перевірка результатів:"
  mysql_count=$(sudo docker compose exec -e MYSQL_PWD=changeme_password mt4-mysql mysql -u mt4_user -e "USE MT4_DB; SELECT COUNT(*) FROM MT4_TRADES WHERE TICKET >= 100000;" | tail -1)
  questdb_count=$(curl -s -G "http://localhost:9000/exec" --data-urlencode "query=SELECT COUNT(*) FROM mt4_trades;" | jq -r '.dataset[0][0]')
  
  echo "MySQL: $mysql_count, QuestDB: $questdb_count"
}

# Запуск тесту
test_etl
```



curl -G "http://localhost:9000/exec" --data-urlencode "query=SELECT count(*) FROM trades;" | jq -r '.dataset[0][0]'

curl -G "http://<questdb-host>:9000/exec" --data-urlencode "query=TRUNCATE TABLE table_name;"




# Швидко перевірити основні компоненти
  docker run --platform linux/amd64 --rm etl-pipeline find /usr -name '*myodbc*'
  -type f
  docker run --platform linux/amd64 --rm etl-pipeline odbcinst -q -d
  docker run --platform linux/amd64 --rm etl-pipeline dpkg -l | grep mysql


docker run --platform linux/amd64 --rm -it test-etl-etl-pipeline bash

  # Всередині контейнера перевірити:

  # 1. Чи є файли MariaDB ODBC драйвера
  find /usr -name "*maodbc*" -type f
  find /usr -name "*odbc*" -name "*.so" -type f

  # 2. Перевірити конфігурацію ODBC
  cat /etc/odbcinst.ini

  # 3. Перевірити чи працює odbcinst команда
  odbcinst -q -d

  # 4. Перевірити встановлені пакети
  dpkg -l | grep odbc
  dpkg -l | grep maria

  # 5. Перевірити чи існує файл драйвера за шляхом з конфігурації
  ls -la /usr/lib/x86_64-linux-gnu/odbc/

  # 6. Перевірити архітектуру
  uname -m