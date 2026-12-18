#include <array>
#include <cstdint>
#include <gtest/gtest.h>
#include <optional>
#include <utility>

#include "ref_model/OrderBook/Types.hpp"
#include "ref_model/TradingEngine/TradingEngineManager.hpp"
#include "ref_model/TradingEngine/Types.hpp"
#include "ref_model/Types.hpp"

namespace {

constexpr std::uint16_t kStockA{1};
constexpr std::uint16_t kStockB{2};
constexpr std::uint16_t kUnfollowedStock{99};

const RiskConfiguration kConfigA{
    .buy_threshold = Price{100},
    .sell_threshold = Price{110},
    .max_position_shares = 1000,
    .max_order_shares = 500,
    .min_order_shares = 10,
    .trade_enable = true,
};

const RiskConfiguration kConfigB{
    .buy_threshold = Price{200},
    .sell_threshold = Price{220},
    .max_position_shares = 1000,
    .max_order_shares = 500,
    .min_order_shares = 10,
    .trade_enable = true,
};

} // namespace

class TestTradingEngineManager : public ::testing::Test {
protected:
  std::array<std::pair<std::uint16_t, RiskConfiguration>, 2> _configs{{
      {kStockA, kConfigA},
      {kStockB, kConfigB},
  }};
  TradingEngineManager _manager{_configs};
};

TEST_F(TestTradingEngineManager, RoutesUpdatesToMatchingStockIndependently) {
  const BboUpdate bbo_a{.best_bid{Price{140}, 100},
                        .best_ask{Price{150}, 100},
                        .stock_id = kStockA};
  EXPECT_FALSE(_manager.ProcessBookUpdate(bbo_a, std::nullopt).has_value());

  const BboUpdate bbo_b{.best_bid{Price{140}, 100},
                        .best_ask{Price{150}, 100},
                        .stock_id = kStockB};
  ASSERT_EQ(_manager.ProcessBookUpdate(bbo_b, std::nullopt),
            (OrderRequest{Price{150}, 100, kStockB, Operation::BUY}));

  const BboUpdate bbo_unknown{.best_bid{Price{10}, 100},
                              .best_ask{Price{20}, 100},
                              .stock_id = kUnfollowedStock};
  EXPECT_FALSE(
      _manager.ProcessBookUpdate(bbo_unknown, std::nullopt).has_value());
}

TEST_F(TestTradingEngineManager,
       UpdateRiskConfigurationAffectsOnlyTargetStock) {
  RiskConfiguration disabled_a = kConfigA;
  disabled_a.trade_enable = false;
  _manager.UpdateRiskConfiguration(kStockA, disabled_a);

  const BboUpdate buy_a{.best_bid{Price{80}, 100},
                        .best_ask{Price{90}, 100},
                        .stock_id = kStockA};
  EXPECT_FALSE(_manager.ProcessBookUpdate(buy_a, std::nullopt).has_value());

  const BboUpdate buy_b{.best_bid{Price{180}, 100},
                        .best_ask{Price{190}, 100},
                        .stock_id = kStockB};
  ASSERT_EQ(_manager.ProcessBookUpdate(buy_b, std::nullopt),
            (OrderRequest{Price{190}, 100, kStockB, Operation::BUY}));
}

TEST_F(TestTradingEngineManager,
       UpdateRiskConfigurationForUnknownStockLeavesTrackedUntouched) {
  RiskConfiguration disabled = kConfigA;
  disabled.trade_enable = false;
  _manager.UpdateRiskConfiguration(kUnfollowedStock, disabled);

  const BboUpdate buy_a{.best_bid{Price{80}, 100},
                        .best_ask{Price{90}, 100},
                        .stock_id = kStockA};
  ASSERT_EQ(_manager.ProcessBookUpdate(buy_a, std::nullopt),
            (OrderRequest{Price{90}, 100, kStockA, Operation::BUY}));
}
