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

struct ItchMessage {
  enum class Type : std::uint8_t { ADD, EXECUTE, CANCEL, DELETE, REPLACE };

  OrderId order_id = OrderId{0};
  OrderId new_order_id = OrderId{0};
  std::uint32_t shares{};
  Price price = Price{0};
  std::uint16_t stock_id{};
  Type type{};
  Operation operation{};
};

struct OrderBookL2Content {
  std::uint32_t shares{};
  Price price = Price{0};
};

struct OrderBookL3Content {
  OrderId order_id = OrderId{0};
  std::uint32_t shares{};
  Price price = Price{0};
  Operation operation{};
};

struct BboUpdate {
  std::pair<Price, std::uint32_t> best_bid = {Price{0}, 0}; // price / quantity
  std::pair<Price, std::uint32_t> best_ask = {Price{0}, 0};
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
