#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>

struct Price {
  explicit Price(std::uint32_t price) : value{price} {};
  std::uint32_t value;

  auto operator<=>(const Price &) const = default;
};

struct OrderId {
  explicit OrderId(std::uint64_t order_id) : value{order_id} {};
  std::uint64_t value;

  bool operator==(const OrderId &) const noexcept = default;
};

template <> struct std::hash<OrderId> {
  std::size_t operator()(const OrderId &order_id) const noexcept {
    return std::hash<decltype(OrderId::value)>{}(order_id.value);
  }
};

enum class Operation : std::uint8_t { BUY, SELL };

struct ItchMessage {
  enum class Type : std::uint8_t { ADD, EXECUTE, CANCEL, DELETE, REPLACE };

  OrderId order_id;
  OrderId new_order_id;
  std::uint32_t shares;
  Price price;
  std::uint16_t stock_id;
  Type type;
  Operation operation;
};

struct OrderBookL2Content {
  std::uint32_t shares;
  Price price;
};

struct OrderBookL3Content {
  OrderId order_id;
  std::uint32_t shares;
  Price price;
  Operation operation;
};

struct BboUpdate {
  std::pair<Price, std::uint32_t> best_bid; // price / quantity
  std::pair<Price, std::uint32_t> best_ask;
  std::uint16_t stock_id;
  bool operator==(const BboUpdate &) const = default;
};

struct OrderCommand {
  Price price;
  std::uint32_t shares;
  std::uint16_t stock_id;
  Operation operation;
};