#pragma once

#include "ref_model/Types.hpp"
#include <cstddef>
#include <cstdint>
#include <format>
#include <functional>
#include <ostream>
#include <utility>

template <> struct std::hash<OrderId> {
  std::size_t operator()(const OrderId &order_id) const noexcept {
    return std::hash<decltype(OrderId::value)>{}(order_id.value);
  }
};

/**
 * @brief Decoded NASDAQ ITCH 5.0 order-lifecycle message consumed by OrderBook.
 */
struct ItchMessage {
  enum class Type : std::uint8_t { ADD, EXECUTE, CANCEL, DELETE, REPLACE };

  OrderId order_id{};     ///< Target order reference (original ID for REPLACE).
  OrderId new_order_id{}; ///< Replacement order ID (used only for REPLACE).
  std::uint32_t shares{}; ///< Order quantity or executed/cancelled delta.
  Price price{};          ///< Limit price (used for ADD and REPLACE).
  std::uint16_t stock_id{}; ///< ITCH stock locate identifier.
  Type type{};
  Operation
      operation{}; ///< Order side (used for ADD; REPLACE inherits from L3).
};

/**
 * @brief Aggregated Level-2 price level entry (total volume at a single price).
 */
struct OrderBookL2Content {
  std::uint32_t shares{};
  Price price{};
};

/**
 * @brief Individual Level-3 order entry tracked by OrderId.
 */
struct OrderBookL3Content {
  OrderId order_id{};
  std::uint32_t shares{};
  Price price{};
  Operation operation{};
};

/**
 * @brief Best Bid and Offer (top-of-book) snapshot emitted when BBO changes.
 */
struct BboUpdate {
  std::pair<Price, std::uint32_t>
      best_bid{}; ///< Best bid {price, shares}; {0, 0} if empty.
  std::pair<Price, std::uint32_t>
      best_ask{}; ///< Best ask {price, shares}; {0, 0} if empty.
  std::uint16_t stock_id{};
  bool operator==(const BboUpdate &) const = default;
  friend std::ostream &operator<<(std::ostream &os,
                                  const BboUpdate &bbo_update) {
    os << std::format("Best bid = [{}$,{}]  Best ask = [{}$,{}]   StockId={}",
                      bbo_update.best_bid.first.value,
                      bbo_update.best_bid.second,
                      bbo_update.best_ask.first.value,
                      bbo_update.best_ask.second, bbo_update.stock_id);
    return os;
  }
};
