#include "mt4_extractor.hpp"
#include <sstream>
#include <iomanip>
#include <iostream>

namespace udpe::mt4 {

MT4Extractor::~MT4Extractor() {
    stop();
    disconnectFromDatabase();
}

bool MT4Extractor::initialize(const MT4Config& cfg) {
    config = cfg;
    last_processed_ticket = config.last_processed_ticket;
    
    return connectToDatabase();
}

bool MT4Extractor::connectToDatabase() {
    SQLRETURN ret;
    
    ret = SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &sql_env);
    if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) {
        return false;
    }
    
    ret = SQLSetEnvAttr(sql_env, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)SQL_OV_ODBC3, 0);
    if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) {
        SQLFreeHandle(SQL_HANDLE_ENV, sql_env);
        return false;
    }
    
    ret = SQLAllocHandle(SQL_HANDLE_DBC, sql_env, &sql_connection);
    if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) {
        SQLFreeHandle(SQL_HANDLE_ENV, sql_env);
        return false;
    }
    
    ret = SQLDriverConnect(sql_connection, NULL,
                          (SQLCHAR*)config.connection_string.c_str(),
                          SQL_NTS, NULL, 0, NULL, SQL_DRIVER_NOPROMPT);
    
    if (ret == SQL_SUCCESS || ret == SQL_SUCCESS_WITH_INFO) {
        connected = true;
        ret = SQLAllocHandle(SQL_HANDLE_STMT, sql_connection, &sql_statement);
        return (ret == SQL_SUCCESS || ret == SQL_SUCCESS_WITH_INFO);
    }
    
    disconnectFromDatabase();
    return false;
}

void MT4Extractor::disconnectFromDatabase() {
    if (sql_statement != SQL_NULL_HSTMT) {
        SQLFreeHandle(SQL_HANDLE_STMT, sql_statement);
        sql_statement = SQL_NULL_HSTMT;
    }
    
    if (sql_connection != SQL_NULL_HDBC) {
        SQLDisconnect(sql_connection);
        SQLFreeHandle(SQL_HANDLE_DBC, sql_connection);
        sql_connection = SQL_NULL_HDBC;
    }
    
    if (sql_env != SQL_NULL_HENV) {
        SQLFreeHandle(SQL_HANDLE_ENV, sql_env);
        sql_env = SQL_NULL_HENV;
    }
    
    connected = false;
}

void MT4Extractor::startBackgroundProcessing() {
    if (running || !connected) {
        return;
    }
    
    running = true;
    background_thread = std::thread([this]() {
        backgroundWorker();
    });
}

void MT4Extractor::stop() {
    running = false;
    if (background_thread.joinable()) {
        background_thread.join();
    }
}

void MT4Extractor::backgroundWorker() {
    while (running && isConnected()) {
        try {
            auto trades = pollForNewTrades();
            if (!trades.empty() && data_callback) {
                for (const auto& trade : trades) {
                    data_callback(trade);
                    
                    if (trade.ticket > last_processed_ticket) {
                        last_processed_ticket = trade.ticket;
                    }
                }
            }
        } catch (const std::exception& e) {
            std::cerr << "Error in MT4Extractor: " << e.what() << std::endl;
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(config.polling_interval_ms));
    }
}

std::vector<TradeData> MT4Extractor::pollForNewTrades() {
    std::vector<TradeData> trades;
    
    if (!isConnected()) {
        return trades;
    }
    
    std::ostringstream query;
    query << "SELECT TICKET, LOGIN, SYMBOL, DIGITS, CMD, VOLUME, "
          << "OPEN_TIME, OPEN_PRICE, SL, TP, CLOSE_TIME, "
          << "COMMISSION, SWAPS, CLOSE_PRICE, PROFIT, COMMENT, "
          << "MAGIC, TIMESTAMP, MODIFY_TIME "
          << "FROM " << config.trades_table << " ";
    
    if (config.monitor_only_new) {
        query << "WHERE TICKET > " << last_processed_ticket << " ";
    }
    
    query << "ORDER BY TICKET";
    
    if (!executeQuery(query.str())) {
        return trades;
    }
    
    SQLRETURN ret;
    while ((ret = SQLFetch(sql_statement)) == SQL_SUCCESS || ret == SQL_SUCCESS_WITH_INFO) {
        trades.push_back(parseTradeFromResult());
    }
    
    SQLCloseCursor(sql_statement);
    return trades;
}

TradeData MT4Extractor::parseTradeFromResult() {
    TradeData trade;
    
    SQLLEN indicator;
    char buffer[256];
    
    SQLGetData(sql_statement, 1, SQL_C_SBIGINT, &trade.ticket, sizeof(trade.ticket), &indicator);
    SQLGetData(sql_statement, 2, SQL_C_SBIGINT, &trade.login, sizeof(trade.login), &indicator);
    
    SQLGetData(sql_statement, 3, SQL_C_CHAR, buffer, sizeof(buffer), &indicator);
    if (indicator != SQL_NULL_DATA) {
        trade.symbol = std::string(buffer);
    }
    
    SQLGetData(sql_statement, 4, SQL_C_SLONG, &trade.digits, sizeof(trade.digits), &indicator);
    SQLGetData(sql_statement, 5, SQL_C_SLONG, &trade.cmd, sizeof(trade.cmd), &indicator);
    SQLGetData(sql_statement, 6, SQL_C_DOUBLE, &trade.volume, sizeof(trade.volume), &indicator);
    
    SQLGetData(sql_statement, 7, SQL_C_CHAR, buffer, sizeof(buffer), &indicator);
    if (indicator != SQL_NULL_DATA) {
        trade.open_time = parseTimestamp(std::string(buffer));
    }
    
    SQLGetData(sql_statement, 8, SQL_C_DOUBLE, &trade.open_price, sizeof(trade.open_price), &indicator);
    SQLGetData(sql_statement, 9, SQL_C_DOUBLE, &trade.sl, sizeof(trade.sl), &indicator);
    SQLGetData(sql_statement, 10, SQL_C_DOUBLE, &trade.tp, sizeof(trade.tp), &indicator);
    
    SQLGetData(sql_statement, 11, SQL_C_CHAR, buffer, sizeof(buffer), &indicator);
    if (indicator != SQL_NULL_DATA) {
        trade.close_time = parseOptionalTimestamp(std::string(buffer));
    }
    
    SQLGetData(sql_statement, 12, SQL_C_DOUBLE, &trade.commission, sizeof(trade.commission), &indicator);
    SQLGetData(sql_statement, 13, SQL_C_DOUBLE, &trade.swaps, sizeof(trade.swaps), &indicator);
    
    double close_price_val;
    SQLGetData(sql_statement, 14, SQL_C_DOUBLE, &close_price_val, sizeof(close_price_val), &indicator);
    if (indicator != SQL_NULL_DATA && close_price_val > 0) {
        trade.close_price = close_price_val;
    }
    
    SQLGetData(sql_statement, 15, SQL_C_DOUBLE, &trade.profit, sizeof(trade.profit), &indicator);
    
    SQLGetData(sql_statement, 16, SQL_C_CHAR, buffer, sizeof(buffer), &indicator);
    if (indicator != SQL_NULL_DATA) {
        trade.comment = std::string(buffer);
    }
    
    SQLGetData(sql_statement, 17, SQL_C_SBIGINT, &trade.magic, sizeof(trade.magic), &indicator);
    
    SQLGetData(sql_statement, 18, SQL_C_CHAR, buffer, sizeof(buffer), &indicator);
    if (indicator != SQL_NULL_DATA) {
        trade.timestamp = parseTimestamp(std::string(buffer));
    }
    
    SQLGetData(sql_statement, 19, SQL_C_CHAR, buffer, sizeof(buffer), &indicator);
    if (indicator != SQL_NULL_DATA) {
        trade.modify_time = parseTimestamp(std::string(buffer));
    }
    
    return trade;
}

bool MT4Extractor::executeQuery(const std::string& query) {
    if (!isConnected()) {
        return false;
    }
    
    SQLRETURN ret = SQLExecDirect(sql_statement, (SQLCHAR*)query.c_str(), SQL_NTS);
    return (ret == SQL_SUCCESS || ret == SQL_SUCCESS_WITH_INFO);
}

std::chrono::system_clock::time_point MT4Extractor::parseTimestamp(const std::string& timestamp_str) {
    std::tm tm = {};
    std::istringstream ss(timestamp_str);
    ss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
    
    return std::chrono::system_clock::from_time_t(std::mktime(&tm));
}

std::optional<std::chrono::system_clock::time_point> MT4Extractor::parseOptionalTimestamp(const std::string& timestamp_str) {
    if (timestamp_str.empty() || timestamp_str.find("1970-01-01") == 0) {
        return std::nullopt;
    }
    
    return parseTimestamp(timestamp_str);
}

} // namespace udpe::mt4