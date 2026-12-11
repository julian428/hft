#pragma once

#include "ref_model/OrderBook/Types.hpp"
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <unordered_map>

class OrderBook {
public:
  explicit OrderBook(std::uint16_t followed_stock_id)
      : _followed_stock_id{followed_stock_id} {};

  [[nodiscard]] auto Process(const ItchMessage &itch_msg) noexcept
      -> std::optional<BboUpdate>;

  [[nodiscard]] auto GetFollowedStockId() const noexcept -> std::uint16_t;

private:
  std::uint16_t _followed_stock_id;
  std::map<Price, OrderBookL2Content, std::greater<>> _bid;
  std::map<Price, OrderBookL2Content> _ask;
  std::unordered_map<OrderId, OrderBookL3Content> _order_book;

  auto Add(const ItchMessage &itch_msg) noexcept -> void;
  auto Subtract(const ItchMessage &itch_msg) noexcept -> void;
  auto Delete(const ItchMessage &itch_msg) noexcept -> void;
  auto Replace(const ItchMessage& itch_msg) noexcept->void;
  auto GetCurrentBbo() const noexcept -> BboUpdate;
};