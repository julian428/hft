#pragma once

#include <compare>
#include <cstdint>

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

enum class Operation : std::uint8_t { BUY, SELL };