#pragma once

#include "ref_model/Types.hpp"
#include <cstdint>

struct OrderRequest {
  Price price;
  std::uint32_t shares;
  std::uint16_t stock_id;
  Operation operation;
  bool operator==(const OrderRequest &) const = default;
};

struct RiskConfiguration {
  Price buy_threshold{Price{0}};
  Price sell_threshold{Price{0}};
  std::uint32_t max_position_shares{};
  std::uint32_t max_order_shares{};
  std::uint32_t min_order_shares{};
  bool trade_enable{}; // positive enable
  bool is_valid{};
};