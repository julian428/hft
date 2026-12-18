#include <array>
#include <cstdint>
#include <gtest/gtest.h>
#include <optional>
#include <utility>

#include "ref_model/OrderBook/OrderBookManager.hpp"
#include "ref_model/OrderBook/Types.hpp"
#include "ref_model/TradingEngine/TradingEngineManager.hpp"
#include "ref_model/TradingEngine/Types.hpp"
#include "ref_model/Types.hpp"

TEST(TestRefModelIntegration, OrderBookToTradingEnginePipeline) {
  constexpr std::uint16_t kStockA{1};
  constexpr std::uint16_t kStockB{2};
  constexpr std::uint16_t kUnfollowedStock{99};

  const std::array<std::uint16_t, 2> stocks{kStockA, kStockB};
  OrderBookManager book_manager{stocks};

  const RiskConfiguration config_a{
      .buy_threshold = Price{100},
      .sell_threshold = Price{110},
      .max_position_shares = 1000,
      .max_order_shares = 500,
      .min_order_shares = 10,
      .trade_enable = true,
  };
  const RiskConfiguration config_b{
      .buy_threshold = Price{200},
      .sell_threshold = Price{220},
      .max_position_shares = 1000,
      .max_order_shares = 500,
      .min_order_shares = 10,
      .trade_enable = true,
  };
  const std::array<std::pair<std::uint16_t, RiskConfiguration>, 2> configs{{
      {kStockA, config_a},
      {kStockB, config_b},
  }};
  TradingEngineManager engine_manager{configs};

  auto run_tick = [&](const ItchMessage &msg) -> std::optional<OrderRequest> {
    if (const auto bbo = book_manager.ProcessMessage(msg); bbo.has_value()) {
      return engine_manager.ProcessBookUpdate(bbo.value(), std::nullopt);
    }
    return std::nullopt;
  };

  const auto buy_req = run_tick(ItchMessage{.order_id = OrderId{1},
                                            .shares = 100,
                                            .price = Price{95},
                                            .stock_id = kStockA,
                                            .type = ItchMessage::Type::ADD,
                                            .operation = Operation::SELL});
  ASSERT_EQ(buy_req, (OrderRequest{Price{95}, 100, kStockA, Operation::BUY}));

  EXPECT_FALSE(run_tick(ItchMessage{.order_id = OrderId{2},
                                    .shares = 100,
                                    .price = Price{250},
                                    .stock_id = kStockB,
                                    .type = ItchMessage::Type::ADD,
                                    .operation = Operation::SELL})
                   .has_value());

  EXPECT_FALSE(run_tick(ItchMessage{.order_id = OrderId{1},
                                    .stock_id = kStockA,
                                    .type = ItchMessage::Type::DELETE})
                   .has_value());

  const auto sell_req = run_tick(ItchMessage{.order_id = OrderId{3},
                                             .shares = 60,
                                             .price = Price{115},
                                             .stock_id = kStockA,
                                             .type = ItchMessage::Type::ADD,
                                             .operation = Operation::BUY});
  ASSERT_EQ(sell_req, (OrderRequest{Price{115}, 60, kStockA, Operation::SELL}));

  EXPECT_FALSE(run_tick(ItchMessage{.order_id = OrderId{4},
                                    .shares = 100,
                                    .price = Price{10},
                                    .stock_id = kUnfollowedStock,
                                    .type = ItchMessage::Type::ADD,
                                    .operation = Operation::SELL})
                   .has_value());
}
