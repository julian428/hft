#include <cstdint>
#include <gtest/gtest.h>
#include <ostream>
#include <string>

#include "ref_model/OrderBook/OrderBook.hpp"
#include "ref_model/OrderBook/Types.hpp"
#include "ref_model/Types.hpp"

namespace {

constexpr std::uint16_t kFollowedStockId{1};

struct ItchMessageTestData {
  std::string name;
  ItchMessage itch_msg;
};

void PrintTo(const ItchMessageTestData &data, std::ostream *os) {
  *os << data.name;
}

auto MakeAdd(std::uint64_t order_id, std::uint32_t shares, std::uint32_t price,
             Operation operation, std::uint16_t stock_id = kFollowedStockId)
    -> ItchMessage {
  return ItchMessage{.order_id = OrderId{order_id},
                     .shares = shares,
                     .price = Price{price},
                     .stock_id = stock_id,
                     .type = ItchMessage::Type::ADD,
                     .operation = operation};
}

auto MakeCancel(std::uint64_t order_id, std::uint32_t shares,
                std::uint16_t stock_id = kFollowedStockId) -> ItchMessage {
  return ItchMessage{.order_id = OrderId{order_id},
                     .shares = shares,
                     .stock_id = stock_id,
                     .type = ItchMessage::Type::CANCEL};
}

auto MakeExecute(std::uint64_t order_id, std::uint32_t shares,
                 std::uint16_t stock_id = kFollowedStockId) -> ItchMessage {
  return ItchMessage{.order_id = OrderId{order_id},
                     .shares = shares,
                     .stock_id = stock_id,
                     .type = ItchMessage::Type::EXECUTE};
}

auto MakeDelete(std::uint64_t order_id,
                std::uint16_t stock_id = kFollowedStockId) -> ItchMessage {
  return ItchMessage{.order_id = OrderId{order_id},
                     .stock_id = stock_id,
                     .type = ItchMessage::Type::DELETE};
}

auto MakeReplace(std::uint64_t old_order_id, std::uint64_t new_order_id,
                 std::uint32_t shares, std::uint32_t price,
                 std::uint16_t stock_id = kFollowedStockId) -> ItchMessage {
  return ItchMessage{.order_id = OrderId{old_order_id},
                     .new_order_id = OrderId{new_order_id},
                     .shares = shares,
                     .price = Price{price},
                     .stock_id = stock_id,
                     .type = ItchMessage::Type::REPLACE};
}

} // namespace

class TestOrderBook : public ::testing::Test {
protected:
  OrderBook _order_book{kFollowedStockId};
};

TEST_F(TestOrderBook, FewBuysWithSamePrice) {
  auto result = _order_book.Process(MakeAdd(1, 30, 110, Operation::BUY));
  ASSERT_EQ(result, (BboUpdate{.best_bid = {Price{110}, 30},
                               .stock_id = kFollowedStockId}));

  result = _order_book.Process(MakeAdd(2, 40, 110, Operation::BUY));
  ASSERT_EQ(result, (BboUpdate{.best_bid = {Price{110}, 70},
                               .stock_id = kFollowedStockId}));

  result = _order_book.Process(MakeAdd(3, 10, 110, Operation::BUY));
  ASSERT_EQ(result, (BboUpdate{.best_bid = {Price{110}, 80},
                               .stock_id = kFollowedStockId}));
}

TEST_F(TestOrderBook, FewBuysWithDifferentPrices) {
  auto result = _order_book.Process(MakeAdd(1, 30, 110, Operation::BUY));
  ASSERT_EQ(result, (BboUpdate{.best_bid = {Price{110}, 30},
                               .stock_id = kFollowedStockId}));

  // Lower bid does not change best bid
  result = _order_book.Process(MakeAdd(2, 40, 100, Operation::BUY));
  EXPECT_FALSE(result.has_value());

  // Adding at current best bid increases volume
  result = _order_book.Process(MakeAdd(3, 10, 110, Operation::BUY));
  ASSERT_EQ(result, (BboUpdate{.best_bid = {Price{110}, 40},
                               .stock_id = kFollowedStockId}));

  // Higher bid becomes the new best bid
  result = _order_book.Process(MakeAdd(4, 25, 115, Operation::BUY));
  ASSERT_EQ(result, (BboUpdate{.best_bid = {Price{115}, 25},
                               .stock_id = kFollowedStockId}));
}

TEST_F(TestOrderBook, FewSellsWithSamePrice) {
  auto result = _order_book.Process(MakeAdd(1, 20, 120, Operation::SELL));
  ASSERT_EQ(result, (BboUpdate{.best_ask = {Price{120}, 20},
                               .stock_id = kFollowedStockId}));

  result = _order_book.Process(MakeAdd(2, 50, 120, Operation::SELL));
  ASSERT_EQ(result, (BboUpdate{.best_ask = {Price{120}, 70},
                               .stock_id = kFollowedStockId}));
}

TEST_F(TestOrderBook, FewSellsWithDifferentPrices) {
  auto result = _order_book.Process(MakeAdd(1, 30, 120, Operation::SELL));
  ASSERT_EQ(result, (BboUpdate{.best_ask = {Price{120}, 30},
                               .stock_id = kFollowedStockId}));

  // Higher ask does not change best ask
  result = _order_book.Process(MakeAdd(2, 40, 130, Operation::SELL));
  EXPECT_FALSE(result.has_value());

  // Lower ask becomes the new best ask
  result = _order_book.Process(MakeAdd(3, 15, 115, Operation::SELL));
  ASSERT_EQ(result, (BboUpdate{.best_ask = {Price{115}, 15},
                               .stock_id = kFollowedStockId}));
}

TEST_F(TestOrderBook, MaintainsBidAndAskIndependently) {
  ASSERT_EQ(_order_book.Process(MakeAdd(1, 50, 100, Operation::BUY)),
            (BboUpdate{.best_bid = {Price{100}, 50},
                       .best_ask = {Price{0}, 0},
                       .stock_id = kFollowedStockId}));

  ASSERT_EQ(_order_book.Process(MakeAdd(2, 80, 105, Operation::SELL)),
            (BboUpdate{.best_bid = {Price{100}, 50},
                       .best_ask = {Price{105}, 80},
                       .stock_id = kFollowedStockId}));
}

TEST_F(TestOrderBook, DeleteBestBidExposesNextLevelAndThenEmpties) {
  ASSERT_TRUE(
      _order_book.Process(MakeAdd(1, 30, 110, Operation::BUY)).has_value());
  EXPECT_FALSE(
      _order_book.Process(MakeAdd(2, 40, 100, Operation::BUY)).has_value());

  ASSERT_EQ(
      _order_book.Process(MakeDelete(1)),
      (BboUpdate{.best_bid = {Price{100}, 40}, .stock_id = kFollowedStockId}));

  ASSERT_EQ(
      _order_book.Process(MakeDelete(2)),
      (BboUpdate{.best_bid = {Price{0}, 0}, .stock_id = kFollowedStockId}));
}

TEST_F(TestOrderBook, DeleteBestAskExposesNextLevelAndThenEmpties) {
  ASSERT_TRUE(
      _order_book.Process(MakeAdd(1, 30, 120, Operation::SELL)).has_value());
  EXPECT_FALSE(
      _order_book.Process(MakeAdd(2, 40, 130, Operation::SELL)).has_value());

  ASSERT_EQ(
      _order_book.Process(MakeDelete(1)),
      (BboUpdate{.best_ask = {Price{130}, 40}, .stock_id = kFollowedStockId}));

  ASSERT_EQ(
      _order_book.Process(MakeDelete(2)),
      (BboUpdate{.best_ask = {Price{0}, 0}, .stock_id = kFollowedStockId}));
}

TEST_F(TestOrderBook, DeleteNonBestLevelDoesNotEmitUpdate) {
  ASSERT_TRUE(
      _order_book.Process(MakeAdd(1, 30, 110, Operation::BUY)).has_value());
  EXPECT_FALSE(
      _order_book.Process(MakeAdd(2, 40, 100, Operation::BUY)).has_value());

  // Removing deeper level does not affect BBO
  EXPECT_FALSE(_order_book.Process(MakeDelete(2)).has_value());

  // Deleting best bid now leaves book empty (not price 100)
  ASSERT_EQ(
      _order_book.Process(MakeDelete(1)),
      (BboUpdate{.best_bid = {Price{0}, 0}, .stock_id = kFollowedStockId}));
}

TEST_F(TestOrderBook, PartialAndFullCancelOnBuy) {
  ASSERT_TRUE(
      _order_book.Process(MakeAdd(1, 100, 110, Operation::BUY)).has_value());
  EXPECT_FALSE(
      _order_book.Process(MakeAdd(2, 50, 105, Operation::BUY)).has_value());

  // Partial cancel: 100 - 30 = 70
  ASSERT_EQ(
      _order_book.Process(MakeCancel(1, 30)),
      (BboUpdate{.best_bid = {Price{110}, 70}, .stock_id = kFollowedStockId}));

  // Second partial cancel: 70 - 20 = 50 (checks L2/L3 sync)
  ASSERT_EQ(
      _order_book.Process(MakeCancel(1, 20)),
      (BboUpdate{.best_bid = {Price{110}, 50}, .stock_id = kFollowedStockId}));

  // Cancel remaining shares (or more) removes order and exposes next level
  ASSERT_EQ(
      _order_book.Process(MakeCancel(1, 60)),
      (BboUpdate{.best_bid = {Price{105}, 50}, .stock_id = kFollowedStockId}));

  // Order 1 is gone, another cancel has no effect
  EXPECT_FALSE(_order_book.Process(MakeCancel(1, 10)).has_value());
}

TEST_F(TestOrderBook, PartialAndFullExecuteOnSell) {
  ASSERT_TRUE(
      _order_book.Process(MakeAdd(1, 80, 120, Operation::SELL)).has_value());
  ASSERT_TRUE(
      _order_book.Process(MakeAdd(2, 40, 120, Operation::SELL)).has_value());
  EXPECT_FALSE(
      _order_book.Process(MakeAdd(3, 60, 125, Operation::SELL)).has_value());

  // Partial execute on order 1: total at 120 drops from 120 to 90
  ASSERT_EQ(
      _order_book.Process(MakeExecute(1, 30)),
      (BboUpdate{.best_ask = {Price{120}, 90}, .stock_id = kFollowedStockId}));

  // Full execute of remaining 50 on order 1: order 2 (40 shares) stays at 120
  ASSERT_EQ(
      _order_book.Process(MakeExecute(1, 50)),
      (BboUpdate{.best_ask = {Price{120}, 40}, .stock_id = kFollowedStockId}));

  // Full execute on order 2 exposes next ask level at 125
  ASSERT_EQ(
      _order_book.Process(MakeExecute(2, 40)),
      (BboUpdate{.best_ask = {Price{125}, 60}, .stock_id = kFollowedStockId}));
}

TEST_F(TestOrderBook, PartialCancelOnNonBestLevelUpdatesHiddenDepth) {
  ASSERT_TRUE(
      _order_book.Process(MakeAdd(1, 30, 110, Operation::BUY)).has_value());
  EXPECT_FALSE(
      _order_book.Process(MakeAdd(2, 50, 100, Operation::BUY)).has_value());

  // Partial cancel on deeper level does not emit BBO update
  EXPECT_FALSE(_order_book.Process(MakeCancel(2, 15)).has_value());

  // Once best bid is deleted, exposed level reflects reduced shares (35)
  ASSERT_EQ(
      _order_book.Process(MakeDelete(1)),
      (BboUpdate{.best_bid = {Price{100}, 35}, .stock_id = kFollowedStockId}));
}

TEST_F(TestOrderBook, ReplaceChangesSharesAndOrderId) {
  ASSERT_EQ(
      _order_book.Process(MakeAdd(1, 30, 110, Operation::BUY)),
      (BboUpdate{.best_bid = {Price{110}, 30}, .stock_id = kFollowedStockId}));

  ASSERT_EQ(
      _order_book.Process(MakeReplace(1, 2, 40, 110)),
      (BboUpdate{.best_bid = {Price{110}, 40}, .stock_id = kFollowedStockId}));

  // Old order_id must no longer exist
  EXPECT_FALSE(_order_book.Process(MakeDelete(1)).has_value());

  // New order_id can be deleted cleanly
  ASSERT_EQ(
      _order_book.Process(MakeDelete(2)),
      (BboUpdate{.best_bid = {Price{0}, 0}, .stock_id = kFollowedStockId}));
}

TEST_F(TestOrderBook, ReplaceChangesPriceAndPreservesSellSide) {
  ASSERT_EQ(
      _order_book.Process(MakeAdd(1, 50, 120, Operation::SELL)),
      (BboUpdate{.best_ask = {Price{120}, 50}, .stock_id = kFollowedStockId}));

  ASSERT_EQ(_order_book.Process(MakeReplace(1, 2, 70, 115)),
            (BboUpdate{.best_bid = {Price{0}, 0},
                       .best_ask = {Price{115}, 70},
                       .stock_id = kFollowedStockId}));
}

TEST_F(TestOrderBook, ReplaceWithExistingNewOrderIdIsRejected) {
  ASSERT_TRUE(
      _order_book.Process(MakeAdd(1, 30, 110, Operation::BUY)).has_value());
  EXPECT_FALSE(
      _order_book.Process(MakeAdd(2, 40, 100, Operation::BUY)).has_value());

  // new_order_id = 2 already belongs to another active order;
  // replace must be rejected without deleting order 1
  EXPECT_FALSE(_order_book.Process(MakeReplace(1, 2, 50, 115)).has_value());

  // Order 1 must still be intact and removable
  ASSERT_EQ(
      _order_book.Process(MakeDelete(1)),
      (BboUpdate{.best_bid = {Price{100}, 40}, .stock_id = kFollowedStockId}));
}

class TestOrderBookInvalidMessages
    : public ::testing::TestWithParam<ItchMessageTestData> {
protected:
  OrderBook _order_book{kFollowedStockId};

  void SetUp() override {
    ASSERT_TRUE(
        _order_book.Process(MakeAdd(1, 50, 100, Operation::BUY)).has_value());
  }
};

TEST_P(TestOrderBookInvalidMessages, RejectsInvalidMessage) {
  const auto &[name, itch_msg] = GetParam();
  ASSERT_FALSE(_order_book.Process(itch_msg).has_value());
}

INSTANTIATE_TEST_SUITE_P(
    InvalidItchMessages, TestOrderBookInvalidMessages,
    ::testing::Values(
        ItchMessageTestData{"AllZeros", ItchMessage{}},
        ItchMessageTestData{
            "WrongStockIdOnAdd",
            MakeAdd(2, 50, 110, Operation::BUY, kFollowedStockId + 1)},
        ItchMessageTestData{"WrongStockIdOnDelete",
                            MakeDelete(1, kFollowedStockId + 1)},
        ItchMessageTestData{"AddZeroShares",
                            MakeAdd(2, 0, 110, Operation::BUY)},
        ItchMessageTestData{"AddZeroPrice", MakeAdd(2, 50, 0, Operation::BUY)},
        ItchMessageTestData{"AddDuplicateOrderId",
                            MakeAdd(1, 25, 110, Operation::BUY)},
        ItchMessageTestData{"CancelZeroShares", MakeCancel(1, 0)},
        ItchMessageTestData{"ExecuteZeroShares", MakeExecute(1, 0)},
        ItchMessageTestData{"CancelUnknownOrderId", MakeCancel(999, 10)},
        ItchMessageTestData{"ExecuteUnknownOrderId", MakeExecute(999, 10)},
        ItchMessageTestData{"DeleteUnknownOrderId", MakeDelete(999)},
        ItchMessageTestData{"ReplaceUnknownOrderId",
                            MakeReplace(999, 1000, 10, 110)},
        ItchMessageTestData{"ReplaceZeroShares", MakeReplace(1, 2, 0, 110)},
        ItchMessageTestData{"ReplaceZeroPrice", MakeReplace(1, 2, 40, 0)},
        ItchMessageTestData{"ReplaceSameOrderId", MakeReplace(1, 1, 40, 110)},
        ItchMessageTestData{
            "InvalidMessageType",
            ItchMessage{.order_id = OrderId{1},
                        .shares = 10,
                        .price = Price{110},
                        .stock_id = kFollowedStockId,
                        .type = static_cast<ItchMessage::Type>(255),
                        .operation = Operation::BUY}}),
    [](const ::testing::TestParamInfo<ItchMessageTestData> &info) {
      return info.param.name;
    });
