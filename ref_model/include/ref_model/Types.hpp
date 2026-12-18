#pragma once

#include <compare>
#include <cstdint>

/**
 * @brief Strong wrapper for fixed-point instrument price.
 */
struct Price {
  explicit Price(std::uint32_t price) : value{price} {};
  Price() = default;
  std::uint32_t value{};

  auto operator<=>(const Price &) const = default;
};

/**
 * @brief Strong wrapper for 64-bit ITCH Order Reference Number.
 */
struct OrderId {
  explicit OrderId(std::uint64_t order_id) : value{order_id} {};
  OrderId() = default;
  std::uint64_t value;

  bool operator==(const OrderId &) const noexcept = default;
};

/**
 * @brief Side of a market order or trade request.
 */
enum class Operation : std::uint8_t { BUY, SELL };