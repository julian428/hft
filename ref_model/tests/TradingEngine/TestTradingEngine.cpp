#include "gtest/gtest.h"
#include <cstdint>
#include <optional>
#include <ostream>
#include <string>

#include "ref_model/OrderBook/Types.hpp"
#include "ref_model/TradingEngine/TradingEngine.hpp"
#include "ref_model/TradingEngine/Types.hpp"
#include "ref_model/Types.hpp"

namespace {

constexpr std::uint16_t kTestedStockId = 1;

const RiskConfiguration kDefaultRiskConfig{
    .buy_threshold = Price{100},
    .sell_threshold = Price{110},
    .max_position_shares = 10000,
    .max_order_shares = 1000,
    .min_order_shares = 10,
    .trade_enable = true,
};

struct TestTradingEngineData {
  std::string name;
  BboUpdate bbo_update;
  std::optional<OrderRequest> expected_order = std::nullopt;
};

void PrintTo(const TestTradingEngineData &data, std::ostream *os) {
  *os << data.name;
}

struct InvalidRiskConfigCase {
  std::string name;
  RiskConfiguration risk_config;
};

void PrintTo(const InvalidRiskConfigCase &data, std::ostream *os) {
  *os << data.name;
}

} // namespace

class TestTradingEngine : public ::testing::Test {
protected:
  TradingEngine _engine{kDefaultRiskConfig, kTestedStockId};
};

TEST_F(TestTradingEngine, TradingDisabled) {
  const BboUpdate bbo_update{.best_bid{Price{15}, 10},
                             .best_ask{Price{90}, 100},
                             .stock_id = kTestedStockId};
  RiskConfiguration risk_config = kDefaultRiskConfig;
  risk_config.trade_enable = false;

  ASSERT_FALSE(_engine.Process(bbo_update, risk_config).has_value());
}

TEST_F(TestTradingEngine, NotMatchingStockId) {
  const BboUpdate bbo_update{
      .best_bid{Price{15}, 10},
      .best_ask{Price{90}, 100},
      .stock_id = static_cast<std::uint16_t>(kTestedStockId + 1)};

  ASSERT_FALSE(_engine.Process(bbo_update).has_value());
}

TEST_F(TestTradingEngine, CrossedAndLockedBookRejected) {
  const BboUpdate locked_book{.best_bid{Price{95}, 100},
                              .best_ask{Price{95}, 100},
                              .stock_id = kTestedStockId};
  const BboUpdate crossed_book{.best_bid{Price{120}, 100},
                               .best_ask{Price{90}, 100},
                               .stock_id = kTestedStockId};

  EXPECT_FALSE(_engine.Process(locked_book).has_value());
  EXPECT_FALSE(_engine.Process(crossed_book).has_value());
}

TEST_F(TestTradingEngine, InvalidRiskUpdateKeepsPreviousValidConfig) {
  RiskConfiguration invalid_config = kDefaultRiskConfig;
  invalid_config.buy_threshold = Price{120};
  invalid_config.sell_threshold = Price{110};

  const BboUpdate buy_bbo{.best_bid{Price{80}, 100},
                          .best_ask{Price{90}, 100},
                          .stock_id = kTestedStockId};

  const auto result = _engine.Process(buy_bbo, invalid_config);
  const OrderRequest expected{.price = Price{90},
                              .shares = 100,
                              .stock_id = kTestedStockId,
                              .operation = Operation::BUY};
  ASSERT_EQ(result, expected);
}

TEST_F(TestTradingEngine, DynamicConfigToggleAndThresholdChange) {
  const BboUpdate bbo{.best_bid{Price{80}, 100},
                      .best_ask{Price{95}, 100},
                      .stock_id = kTestedStockId};

  RiskConfiguration disabled = kDefaultRiskConfig;
  disabled.trade_enable = false;
  EXPECT_FALSE(_engine.Process(bbo, disabled).has_value());

  RiskConfiguration lower_buy_threshold = kDefaultRiskConfig;
  lower_buy_threshold.buy_threshold = Price{90};
  EXPECT_FALSE(_engine.Process(bbo, lower_buy_threshold).has_value());

  RiskConfiguration reenabled = kDefaultRiskConfig;
  const auto result = _engine.Process(bbo, reenabled);
  const OrderRequest expected{.price = Price{95},
                              .shares = 100,
                              .stock_id = kTestedStockId,
                              .operation = Operation::BUY};
  ASSERT_EQ(result, expected);
}

TEST_F(TestTradingEngine, BuyRespectsMaxPositionLimit) {
  RiskConfiguration small_pos_config = kDefaultRiskConfig;
  small_pos_config.max_position_shares = 1500;
  small_pos_config.max_order_shares = 1000;
  TradingEngine engine{small_pos_config, kTestedStockId};

  const BboUpdate buy_bbo{.best_bid{Price{80}, 100},
                          .best_ask{Price{90}, 1000},
                          .stock_id = kTestedStockId};

  const auto first = engine.Process(buy_bbo);
  ASSERT_EQ(first,
            (OrderRequest{Price{90}, 1000, kTestedStockId, Operation::BUY}));

  const auto second = engine.Process(buy_bbo);
  ASSERT_EQ(second,
            (OrderRequest{Price{90}, 500, kTestedStockId, Operation::BUY}));

  const auto third = engine.Process(buy_bbo);
  EXPECT_FALSE(third.has_value());
}

TEST_F(TestTradingEngine, BuyRejectedWhenRemainingCapacityBelowMinOrder) {
  RiskConfiguration tight_config = kDefaultRiskConfig;
  tight_config.max_position_shares = 1005;
  tight_config.max_order_shares = 1000;
  tight_config.min_order_shares = 10;
  TradingEngine engine{tight_config, kTestedStockId};

  const BboUpdate buy_bbo{.best_bid{Price{80}, 100},
                          .best_ask{Price{90}, 1000},
                          .stock_id = kTestedStockId};

  ASSERT_TRUE(engine.Process(buy_bbo).has_value());

  EXPECT_FALSE(engine.Process(buy_bbo).has_value());
}

TEST_F(TestTradingEngine, BuyThenSellRoundTripUpdatesPosition) {
  const BboUpdate buy_bbo{.best_bid{Price{80}, 100},
                          .best_ask{Price{90}, 500},
                          .stock_id = kTestedStockId};
  const BboUpdate sell_bbo{.best_bid{Price{120}, 300},
                           .best_ask{Price{125}, 100},
                           .stock_id = kTestedStockId};

  ASSERT_EQ(_engine.Process(buy_bbo),
            (OrderRequest{Price{90}, 500, kTestedStockId, Operation::BUY}));

  ASSERT_EQ(_engine.Process(sell_bbo),
            (OrderRequest{Price{120}, 300, kTestedStockId, Operation::SELL}));

  ASSERT_EQ(_engine.Process(sell_bbo),
            (OrderRequest{Price{120}, 200, kTestedStockId, Operation::SELL}));

  EXPECT_FALSE(_engine.Process(sell_bbo).has_value());
}

TEST_F(TestTradingEngine, SellClampedToMaxOrderShares) {
  const BboUpdate buy_bbo{.best_bid{Price{80}, 100},
                          .best_ask{Price{90}, 1000},
                          .stock_id = kTestedStockId};
  ASSERT_TRUE(_engine.Process(buy_bbo).has_value());
  ASSERT_TRUE(_engine.Process(buy_bbo).has_value()); // position = 2000

  const BboUpdate big_bid{.best_bid{Price{120}, 1500},
                          .best_ask{Price{125}, 100},
                          .stock_id = kTestedStockId};
  ASSERT_EQ(_engine.Process(big_bid),
            (OrderRequest{Price{120}, 1000, kTestedStockId, Operation::SELL}));
}

class TestTradingEngineInvalidConfig
    : public ::testing::TestWithParam<InvalidRiskConfigCase> {};

TEST_P(TestTradingEngineInvalidConfig, RejectsTradingWhenConstructedInvalid) {
  const auto &[name, invalid_config] = GetParam();
  TradingEngine engine{invalid_config, kTestedStockId};

  const BboUpdate buy_bbo{.best_bid{Price{15}, 10},
                          .best_ask{Price{90}, 100},
                          .stock_id = kTestedStockId};
  EXPECT_FALSE(engine.Process(buy_bbo).has_value());
}

INSTANTIATE_TEST_SUITE_P(
    InvalidRiskConfigs, TestTradingEngineInvalidConfig,
    ::testing::Values(
        InvalidRiskConfigCase{"AllZeroes",
                              RiskConfiguration{.buy_threshold = Price{0},
                                                .sell_threshold = Price{0},
                                                .max_position_shares = 0,
                                                .max_order_shares = 0,
                                                .min_order_shares = 0,
                                                .trade_enable = true}},
        InvalidRiskConfigCase{"BuyGreaterThanSell",
                              RiskConfiguration{.buy_threshold = Price{120},
                                                .sell_threshold = Price{110},
                                                .max_position_shares = 10000,
                                                .max_order_shares = 1000,
                                                .min_order_shares = 10,
                                                .trade_enable = true}},
        InvalidRiskConfigCase{"BuyEqualToSell",
                              RiskConfiguration{.buy_threshold = Price{100},
                                                .sell_threshold = Price{100},
                                                .max_position_shares = 10000,
                                                .max_order_shares = 1000,
                                                .min_order_shares = 10,
                                                .trade_enable = true}},
        InvalidRiskConfigCase{"ZeroMaxPositionShares",
                              RiskConfiguration{.buy_threshold = Price{100},
                                                .sell_threshold = Price{110},
                                                .max_position_shares = 0,
                                                .max_order_shares = 1000,
                                                .min_order_shares = 10,
                                                .trade_enable = true}},
        InvalidRiskConfigCase{"ZeroMaxOrderShares",
                              RiskConfiguration{.buy_threshold = Price{100},
                                                .sell_threshold = Price{110},
                                                .max_position_shares = 10000,
                                                .max_order_shares = 0,
                                                .min_order_shares = 10,
                                                .trade_enable = true}},
        InvalidRiskConfigCase{"ZeroMinOrderShares",
                              RiskConfiguration{.buy_threshold = Price{100},
                                                .sell_threshold = Price{110},
                                                .max_position_shares = 10000,
                                                .max_order_shares = 1000,
                                                .min_order_shares = 0,
                                                .trade_enable = true}}),
    [](const ::testing::TestParamInfo<InvalidRiskConfigCase> &info) {
      return info.param.name;
    });

class TestTradingEngineBuyParameterized
    : public ::testing::TestWithParam<TestTradingEngineData> {
protected:
  TradingEngine _engine{kDefaultRiskConfig, kTestedStockId};
};

TEST_P(TestTradingEngineBuyParameterized, SingleBboUpdate) {
  const auto &[name, bbo_update, expected_order] = GetParam();
  const auto result = _engine.Process(bbo_update);
  ASSERT_EQ(expected_order, result);
}

INSTANTIATE_TEST_SUITE_P(
    BuyTests, TestTradingEngineBuyParameterized,
    ::testing::Values(
        TestTradingEngineData{"BuyBelowThreshold",
                              BboUpdate{.best_bid{Price{15}, 10},
                                        .best_ask{Price{90}, 100},
                                        .stock_id = kTestedStockId},
                              OrderRequest{.price = Price{90},
                                           .shares = 100,
                                           .stock_id = kTestedStockId,
                                           .operation = Operation::BUY}},
        TestTradingEngineData{"BuyAtExactThreshold",
                              BboUpdate{.best_bid{Price{80}, 50},
                                        .best_ask{Price{100}, 200},
                                        .stock_id = kTestedStockId},
                              OrderRequest{.price = Price{100},
                                           .shares = 200,
                                           .stock_id = kTestedStockId,
                                           .operation = Operation::BUY}},
        TestTradingEngineData{"BuyAboveThresholdRejected",
                              BboUpdate{.best_bid{Price{95}, 50},
                                        .best_ask{Price{101}, 200},
                                        .stock_id = kTestedStockId},
                              std::nullopt},
        TestTradingEngineData{"BuyAtMinOrderShares",
                              BboUpdate{.best_bid{Price{80}, 50},
                                        .best_ask{Price{95}, 10},
                                        .stock_id = kTestedStockId},
                              OrderRequest{.price = Price{95},
                                           .shares = 10,
                                           .stock_id = kTestedStockId,
                                           .operation = Operation::BUY}},
        TestTradingEngineData{"BuyBelowMinOrderSharesRejected",
                              BboUpdate{.best_bid{Price{80}, 50},
                                        .best_ask{Price{95}, 9},
                                        .stock_id = kTestedStockId},
                              std::nullopt},
        TestTradingEngineData{"BuyClampedToMaxOrderShares",
                              BboUpdate{.best_bid{Price{80}, 50},
                                        .best_ask{Price{95}, 2500},
                                        .stock_id = kTestedStockId},
                              OrderRequest{.price = Price{95},
                                           .shares = 1000,
                                           .stock_id = kTestedStockId,
                                           .operation = Operation::BUY}},
        TestTradingEngineData{"BuyWithEmptyBidSide",
                              BboUpdate{.best_bid{Price{0}, 0},
                                        .best_ask{Price{95}, 150},
                                        .stock_id = kTestedStockId},
                              OrderRequest{.price = Price{95},
                                           .shares = 150,
                                           .stock_id = kTestedStockId,
                                           .operation = Operation::BUY}},
        TestTradingEngineData{"ZeroAskPriceRejected",
                              BboUpdate{.best_bid{Price{80}, 50},
                                        .best_ask{Price{0}, 100},
                                        .stock_id = kTestedStockId},
                              std::nullopt},
        TestTradingEngineData{"ZeroAskSharesRejected",
                              BboUpdate{.best_bid{Price{80}, 50},
                                        .best_ask{Price{90}, 0},
                                        .stock_id = kTestedStockId},
                              std::nullopt},
        TestTradingEngineData{"SellWithZeroPositionRejected",
                              BboUpdate{.best_bid{Price{120}, 100},
                                        .best_ask{Price{125}, 100},
                                        .stock_id = kTestedStockId},
                              std::nullopt}),
    [](const ::testing::TestParamInfo<TestTradingEngineData> &info) {
      return info.param.name;
    });

class TestTradingEngineSellParameterized
    : public ::testing::TestWithParam<TestTradingEngineData> {
protected:
  TradingEngine _engine{kDefaultRiskConfig, kTestedStockId};

  void SetUp() override {
    const BboUpdate initial_buy{.best_bid{Price{80}, 100},
                                .best_ask{Price{90}, 500},
                                .stock_id = kTestedStockId};
    ASSERT_EQ(_engine.Process(initial_buy),
              (OrderRequest{Price{90}, 500, kTestedStockId, Operation::BUY}));
  }
};

TEST_P(TestTradingEngineSellParameterized, SingleBboUpdateWithInitialPosition) {
  const auto &[name, bbo_update, expected_order] = GetParam();
  const auto result = _engine.Process(bbo_update);
  ASSERT_EQ(expected_order, result);
}

INSTANTIATE_TEST_SUITE_P(
    SellTests, TestTradingEngineSellParameterized,
    ::testing::Values(
        TestTradingEngineData{"SellAboveThreshold",
                              BboUpdate{.best_bid{Price{120}, 200},
                                        .best_ask{Price{125}, 100},
                                        .stock_id = kTestedStockId},
                              OrderRequest{.price = Price{120},
                                           .shares = 200,
                                           .stock_id = kTestedStockId,
                                           .operation = Operation::SELL}},
        TestTradingEngineData{"SellAtExactThreshold",
                              BboUpdate{.best_bid{Price{110}, 200},
                                        .best_ask{Price{115}, 100},
                                        .stock_id = kTestedStockId},
                              OrderRequest{.price = Price{110},
                                           .shares = 200,
                                           .stock_id = kTestedStockId,
                                           .operation = Operation::SELL}},
        TestTradingEngineData{"SellBelowThresholdRejected",
                              BboUpdate{.best_bid{Price{109}, 200},
                                        .best_ask{Price{115}, 100},
                                        .stock_id = kTestedStockId},
                              std::nullopt},
        TestTradingEngineData{"SellAtMinOrderShares",
                              BboUpdate{.best_bid{Price{120}, 10},
                                        .best_ask{Price{125}, 100},
                                        .stock_id = kTestedStockId},
                              OrderRequest{.price = Price{120},
                                           .shares = 10,
                                           .stock_id = kTestedStockId,
                                           .operation = Operation::SELL}},
        TestTradingEngineData{"SellBelowMinOrderSharesRejected",
                              BboUpdate{.best_bid{Price{120}, 9},
                                        .best_ask{Price{125}, 100},
                                        .stock_id = kTestedStockId},
                              std::nullopt},
        TestTradingEngineData{"SellClampedToOwnedPosition",
                              BboUpdate{.best_bid{Price{120}, 800},
                                        .best_ask{Price{125}, 100},
                                        .stock_id = kTestedStockId},
                              OrderRequest{.price = Price{120},
                                           .shares = 500,
                                           .stock_id = kTestedStockId,
                                           .operation = Operation::SELL}},
        TestTradingEngineData{"SellWithEmptyAskSide",
                              BboUpdate{.best_bid{Price{120}, 200},
                                        .best_ask{Price{0}, 0},
                                        .stock_id = kTestedStockId},
                              OrderRequest{.price = Price{120},
                                           .shares = 200,
                                           .stock_id = kTestedStockId,
                                           .operation = Operation::SELL}},
        TestTradingEngineData{"ZeroBidPriceRejected",
                              BboUpdate{.best_bid{Price{0}, 200},
                                        .best_ask{Price{125}, 100},
                                        .stock_id = kTestedStockId},
                              std::nullopt},
        TestTradingEngineData{"ZeroBidSharesRejected",
                              BboUpdate{.best_bid{Price{120}, 0},
                                        .best_ask{Price{125}, 100},
                                        .stock_id = kTestedStockId},
                              std::nullopt}),
    [](const ::testing::TestParamInfo<TestTradingEngineData> &info) {
      return info.param.name;
    });
