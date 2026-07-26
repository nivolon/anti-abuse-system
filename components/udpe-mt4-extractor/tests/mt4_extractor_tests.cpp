#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "trade_data.hpp"
#include "mt4_extractor.hpp"

using namespace udpe::mt4;
using ::testing::_;
using ::testing::Return;
using ::testing::StrictMock;

class MockMT4Extractor {
public:
    MOCK_METHOD(bool, initialize, (const MT4Config&));
    MOCK_METHOD(bool, isConnected, (), (const));
    MOCK_METHOD(void, setDataCallback, (std::function<void(const TradeData&)>));
    MOCK_METHOD(void, startBackgroundProcessing, ());
    MOCK_METHOD(void, stop, ());
};

class MT4ExtractorTest : public ::testing::Test {
protected:
    void SetUp() override {
        config.connection_string = "test_connection";
        config.polling_interval_ms = 100;
        config.trades_table = "TEST_TRADES";
        config.monitor_only_new = true;
        config.last_processed_ticket = 0;
    }

    MT4Config config;
};

TEST_F(MT4ExtractorTest, TradeDataValidation) {
    TradeData trade;
    trade.ticket = 123456;
    trade.login = 789012;
    trade.symbol = "EURUSD";
    trade.cmd = 0; // BUY
    
    EXPECT_TRUE(trade.isValid());
    EXPECT_TRUE(trade.isOpenTrade());
    EXPECT_FALSE(trade.isClosedTrade());
    EXPECT_FALSE(trade.isBalanceOperation());
}

TEST_F(MT4ExtractorTest, TradeDataBalanceOperation) {
    TradeData trade;
    trade.ticket = 123456;
    trade.login = 789012;
    trade.cmd = 6; // Balance operation
    
    EXPECT_TRUE(trade.isValid());
    EXPECT_FALSE(trade.isOpenTrade());
    EXPECT_FALSE(trade.isClosedTrade());
    EXPECT_TRUE(trade.isBalanceOperation());
}

TEST_F(MT4ExtractorTest, TradeDataClosedTrade) {
    TradeData trade;
    trade.ticket = 123456;
    trade.login = 789012;
    trade.cmd = 0; // BUY
    trade.close_time = std::chrono::system_clock::now();
    
    EXPECT_TRUE(trade.isValid());
    EXPECT_FALSE(trade.isOpenTrade());
    EXPECT_TRUE(trade.isClosedTrade());
    EXPECT_FALSE(trade.isBalanceOperation());
}

TEST_F(MT4ExtractorTest, InvalidTradeData) {
    TradeData trade;
    // Default constructed trade should be invalid
    EXPECT_FALSE(trade.isValid());
}

TEST_F(MT4ExtractorTest, ConfigValidation) {
    EXPECT_EQ(config.connection_string, "test_connection");
    EXPECT_EQ(config.polling_interval_ms, 100);
    EXPECT_EQ(config.trades_table, "TEST_TRADES");
    EXPECT_TRUE(config.monitor_only_new);
    EXPECT_EQ(config.last_processed_ticket, 0);
}

class MT4ExtractorIntegrationTest : public ::testing::Test {
protected:
    void SetUp() override {
        // These tests would require actual database setup
        // For now, they're disabled by default
    }
};

// Integration tests would go here if database is available
TEST_F(MT4ExtractorIntegrationTest, DISABLED_DatabaseConnection) {
    MT4Extractor extractor;
    MT4Config config;
    config.connection_string = "DRIVER={SQL Server};SERVER=localhost;DATABASE=MT4;Trusted_Connection=yes;";
    
    // This would require actual MT4 database setup
    // bool result = extractor.initialize(config);
    // EXPECT_TRUE(result);
    // EXPECT_TRUE(extractor.isConnected());
}

TEST_F(MT4ExtractorIntegrationTest, DISABLED_DataExtraction) {
    // This would test actual data extraction from MT4 database
    // Requires setup with real database and data
}

// Mock-based unit tests for extractor logic
class MT4ExtractorUnitTest : public ::testing::Test {
protected:
    void SetUp() override {
        callback_called = false;
        extracted_data = {};
    }
    
    bool callback_called = false;
    TradeData extracted_data;
    
    void dataCallback(const TradeData& data) {
        callback_called = true;
        extracted_data = data;
    }
};

TEST_F(MT4ExtractorUnitTest, CallbackExecution) {
    TradeData trade;
    trade.ticket = 12345;
    trade.login = 67890;
    trade.symbol = "EURUSD";
    
    // Simulate callback execution
    dataCallback(trade);
    
    EXPECT_TRUE(callback_called);
    EXPECT_EQ(extracted_data.ticket, 12345);
    EXPECT_EQ(extracted_data.symbol, "EURUSD");
}