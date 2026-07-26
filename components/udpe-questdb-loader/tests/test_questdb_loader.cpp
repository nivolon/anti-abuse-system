#include <gtest/gtest.h>
#include "../include/questdb_loader.hpp"
#include <chrono>
#include <optional>

using namespace udpe::questdb;

// Mock data structure that satisfies QuestDBLoadable concept
struct MockQuestDBTradeData {
    // Source identification
    std::string data_source;
    int broker_id;
    
    // Core trade identification
    int64_t ticket;
    int64_t login;
    
    // Full trade details
    std::string symbol;
    int digits;
    int cmd;
    double volume;
    std::chrono::system_clock::time_point open_time;
    double open_price;
    double sl;
    double tp;
    std::optional<std::chrono::system_clock::time_point> close_time;
    std::optional<double> close_price;
    double commission;
    double swaps;
    double profit;
    std::string comment;
    int64_t magic;
    std::optional<std::chrono::system_clock::time_point> expiration;
    int reason;
    double conv_rate1;
    double conv_rate2;
    
    // Source metadata
    double source_reliability;
    std::chrono::system_clock::time_point data_ingestion_time;
    std::chrono::system_clock::time_point modify_time;
    
    // Normalized fields
    double profit_usd;
    double volume_usd;
    std::optional<double> account_balance_after;
    
    // Risk pre-calculations
    double trade_risk_score;
    double drawdown_percentage;
    
    // ETL processing metadata
    std::chrono::system_clock::time_point processed_at;
};

class QuestDBLoaderTest : public ::testing::Test {
public:
    void SetUp() override {
        config_.host = "127.0.0.1";
        config_.port = 9009; // QuestDB default InfluxDB line protocol port
        config_.table = "trades_stream";
        config_.connection_timeout_ms = 5000;
        config_.retry_attempts = 3;
    }
    
    static MockQuestDBTradeData createValidTradeData() {
        MockQuestDBTradeData data;
        
        // Source identification
        data.data_source = "MT4_Test";
        data.broker_id = 12345;
        
        // Core trade identification
        data.ticket = 987654321;
        data.login = 123456;
        
        // Full trade details
        data.symbol = "EURUSD";
        data.digits = 5;
        data.cmd = 0; // Buy
        data.volume = 1.0;
        data.open_time = std::chrono::system_clock::now();
        data.open_price = 1.1234;
        data.sl = 1.1200;
        data.tp = 1.1300;
        data.close_time = std::nullopt;
        data.close_price = std::nullopt;
        data.commission = -5.0;
        data.swaps = 0.0;
        data.profit = 50.0;
        data.comment = "Test trade";
        data.magic = 123456;
        data.expiration = std::nullopt;
        data.reason = 0;
        data.conv_rate1 = 1.0;
        data.conv_rate2 = 1.0;
        
        // Source metadata
        data.source_reliability = 0.95;
        data.data_ingestion_time = std::chrono::system_clock::now();
        data.modify_time = std::chrono::system_clock::now();
        
        // Normalized fields
        data.profit_usd = 55.0;
        data.volume_usd = 11234.0;
        data.account_balance_after = std::nullopt;
        
        // Risk pre-calculations
        data.trade_risk_score = 15.5;
        data.drawdown_percentage = 2.5;
        
        // ETL processing metadata
        data.processed_at = std::chrono::system_clock::now();
        
        return data;
    }
    
    QuestDBConfig config_;
};

TEST_F(QuestDBLoaderTest, LoaderInitialization) {
    QuestDBLoader<MockQuestDBTradeData> loader;
    
    // Valid config should succeed (even if connection fails)
    EXPECT_NO_THROW(loader.initialize(config_));
}

TEST_F(QuestDBLoaderTest, InvalidConfigInitialization) {
    QuestDBLoader<MockQuestDBTradeData> loader;
    
    // Empty host should fail
    QuestDBConfig invalid_config = config_;
    invalid_config.host = "";
    EXPECT_FALSE(loader.initialize(invalid_config));
    
    // Empty table should fail
    invalid_config = config_;
    invalid_config.table = "";
    EXPECT_FALSE(loader.initialize(invalid_config));
    
    // Invalid port should fail
    invalid_config = config_;
    invalid_config.port = 0;
    EXPECT_FALSE(loader.initialize(invalid_config));
}

TEST_F(QuestDBLoaderTest, LineProtocolSerialization) {
    QuestDBLoader<MockQuestDBTradeData> loader;
    EXPECT_TRUE(loader.initialize(config_));
    
    MockQuestDBTradeData trade_data = createValidTradeData();
    
    // Access private method via friendship or public interface
    // For now, we'll test the load method which uses serialization internally
    // The load method will fail due to no QuestDB server, but serialization should work
    EXPECT_NO_THROW(loader.load(trade_data));
}

TEST_F(QuestDBLoaderTest, ConceptCompliance) {
    // Test that MockQuestDBTradeData satisfies QuestDBLoadable concept
    static_assert(QuestDBLoadable<MockQuestDBTradeData>);
    SUCCEED();
}

TEST_F(QuestDBLoaderTest, EscapeSpecialCharacters) {
    QuestDBLoader<MockQuestDBTradeData> loader;
    EXPECT_TRUE(loader.initialize(config_));
    
    MockQuestDBTradeData trade_data = createValidTradeData();
    
    // Test data with special characters
    trade_data.symbol = "EUR,USD=Test Space";
    trade_data.comment = "Test comment with \"quotes\" and special chars";
    trade_data.data_source = "MT4,Test=Source With Spaces";
    
    // Should not throw exception during serialization
    EXPECT_NO_THROW(loader.load(trade_data));
}

TEST_F(QuestDBLoaderTest, OptionalFieldHandling) {
    QuestDBLoader<MockQuestDBTradeData> loader;
    EXPECT_TRUE(loader.initialize(config_));
    
    MockQuestDBTradeData trade_data = createValidTradeData();
    
    // Test with optional fields set
    trade_data.close_time = std::chrono::system_clock::now();
    trade_data.close_price = 1.1250;
    trade_data.expiration = std::chrono::system_clock::now() + std::chrono::hours(24);
    trade_data.account_balance_after = 1000.0;
    
    EXPECT_NO_THROW(loader.load(trade_data));
    
    // Test with optional fields unset
    trade_data.close_time = std::nullopt;
    trade_data.close_price = std::nullopt;
    trade_data.expiration = std::nullopt;
    trade_data.account_balance_after = std::nullopt;
    
    EXPECT_NO_THROW(loader.load(trade_data));
}

TEST(PerformanceTest, LoadSpeedTest) {
    QuestDBConfig config;
    config.host = "127.0.0.1";
    config.port = 9009;
    config.table = "trades_stream";
    config.connection_timeout_ms = 1000;
    config.retry_attempts = 1;
    
    QuestDBLoader<MockQuestDBTradeData> loader;
    EXPECT_TRUE(loader.initialize(config));
    
    MockQuestDBTradeData trade_data = QuestDBLoaderTest::createValidTradeData();
    
    constexpr int num_loads = 1000;
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int i = 0; i < num_loads; ++i) {
        trade_data.ticket = i;
        // This will fail due to no QuestDB server, but measures serialization performance
        loader.load(trade_data);
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    
    // Should complete serialization very quickly
    // Note: actual network operations will fail, but serialization should be fast
    EXPECT_LT(duration.count(), 100000); // Less than 100ms for 1k serializations
}