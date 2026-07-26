#pragma once

#include "trade_data.hpp"
#include <functional>
#include <vector>
#include <thread>
#include <atomic>
#include <memory>

#include <sql.h>
#include <sqlext.h>

namespace udpe::mt4 {

class MT4Extractor {
private:
    std::function<void(const TradeData&)> data_callback;
    std::thread background_thread;
    std::atomic<bool> running{false};
    std::atomic<bool> connected{false};
    
    SQLHENV sql_env = SQL_NULL_HENV;
    SQLHDBC sql_connection = SQL_NULL_HDBC;
    SQLHSTMT sql_statement = SQL_NULL_HSTMT;
    
    MT4Config config;
    int64_t last_processed_ticket = 0;
    
public:
    MT4Extractor() = default;
    ~MT4Extractor();
    
    MT4Extractor(const MT4Extractor&) = delete;
    MT4Extractor& operator=(const MT4Extractor&) = delete;
    MT4Extractor(MT4Extractor&&) = delete;
    MT4Extractor& operator=(MT4Extractor&&) = delete;
    
    bool initialize(const MT4Config& config);
    bool isConnected() const { return connected.load(); }
    
    void setDataCallback(std::function<void(const TradeData&)> callback) {
        data_callback = std::move(callback);
    }
    
    void startBackgroundProcessing();
    void stop();
    
private:
    bool connectToDatabase();
    void disconnectFromDatabase();
    
    std::vector<TradeData> pollForNewTrades();
    TradeData parseTradeFromResult();
    
    std::chrono::system_clock::time_point parseTimestamp(const std::string& timestamp_str);
    std::optional<std::chrono::system_clock::time_point> parseOptionalTimestamp(const std::string& timestamp_str);
    
    void backgroundWorker();
    bool executeQuery(const std::string& query);
};

} // namespace udpe::mt4