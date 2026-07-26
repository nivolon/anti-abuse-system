#pragma once

#include <string>
#include <chrono>
#include <optional>

namespace udpe::mt4 {

struct TradeData {
    int64_t ticket = 0;
    int64_t login = 0;
    std::string symbol;
    int digits = 0;
    int cmd = 0;  // 0=buy, 1=sell, 6=balance
    double volume = 0.0;

    std::chrono::system_clock::time_point open_time;
    double open_price = 0.0;
    double sl = 0.0;
    double tp = 0.0;

    std::optional<std::chrono::system_clock::time_point> close_time;
    std::optional<double> close_price;

    double commission = 0.0;
    double swaps = 0.0;
    double profit = 0.0;

    std::string comment;
    int64_t magic = 0;
    
    std::chrono::system_clock::time_point timestamp;
    std::chrono::system_clock::time_point modify_time;
    
    TradeData() = default;
    
    bool isOpenTrade() const {
        return !close_time.has_value() && cmd < 2;
    }
    
    bool isClosedTrade() const {
        return close_time.has_value() && cmd < 2;
    }
    
    bool isBalanceOperation() const {
        return cmd == 6;
    }
    
    bool isValid() const {
        return ticket > 0 && login > 0;
    }
};

struct MT4Config {
    std::string connection_string;
    int polling_interval_ms = 1000;
    std::string trades_table = "MT4_TRADES";
    bool monitor_only_new = true;
    int64_t last_processed_ticket = 0;
};

} // namespace udpe::mt4