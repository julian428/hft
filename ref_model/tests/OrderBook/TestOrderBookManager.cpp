#include <array>
#include <cstdint>
#include <gtest/gtest.h>

#include "ref_model/OrderBook/OrderBookManager.hpp"
#include "ref_model/OrderBook/Types.hpp"
#include "ref_model/Types.hpp"

namespace {

constexpr std::uint16_t kStockA{1};
constexpr std::uint16_t kStockB{2};
constexpr std::uint16_t kUnfollowedStock{99};

auto MakeAdd(std::uint64_t order_id, std::uint32_t shares, std::uint32_t price,
             Operation operation, std::uint16_t stock_id) -> ItchMessage {
  return ItchMessage{.order_id = OrderId{order_id},
                     .shares = shares,
                     .price = Price{price},
                     .stock_id = stock_id,
                     .type = ItchMessage::Type::ADD,
                     .operation = operation};
}

} // namespace

class TestOrderBookManager : public ::testing::Test {
protected:
  static constexpr std::array<std::uint16_t, 2> kStocks{kStockA, kStockB};
  OrderBookManager _manager{kStocks};
};

TEST_F(TestOrderBookManager, RoutesMessagesToMatchingStockIndependently) {
  const auto res_a =
      _manager.ProcessMessage(MakeAdd(1, 50, 100, Operation::BUY, kStockA));
  ASSERT_EQ(res_a, (BboUpdate{.best_bid = {Price{100}, 50},
                              .best_ask = {Price{0}, 0},
                              .stock_id = kStockA}));

  const auto res_b =
      _manager.ProcessMessage(MakeAdd(1, 80, 200, Operation::SELL, kStockB));
  ASSERT_EQ(res_b, (BboUpdate{.best_bid = {Price{0}, 0},
                              .best_ask = {Price{200}, 80},
                              .stock_id = kStockB}));

  const auto del_a =
      _manager.ProcessMessage(ItchMessage{.order_id = OrderId{1},
                                          .stock_id = kStockA,
                                          .type = ItchMessage::Type::DELETE});
  ASSERT_EQ(del_a, (BboUpdate{.best_bid = {Price{0}, 0},
                              .best_ask = {Price{0}, 0},
                              .stock_id = kStockA}));

  EXPECT_FALSE(
      _manager.ProcessMessage(MakeAdd(2, 10, 210, Operation::SELL, kStockB))
          .has_value());
}

TEST_F(TestOrderBookManager, IgnoresUnfollowedStockId) {
  EXPECT_FALSE(
      _manager
          .ProcessMessage(MakeAdd(1, 50, 100, Operation::BUY, kUnfollowedStock))
          .has_value());
}

TEST(TestOrderBookManagerEmpty, IgnoresAllMessages) {
  OrderBookManager empty_manager{{}};
  EXPECT_FALSE(
      empty_manager.ProcessMessage(MakeAdd(1, 50, 100, Operation::BUY, kStockA))
          .has_value());
}
