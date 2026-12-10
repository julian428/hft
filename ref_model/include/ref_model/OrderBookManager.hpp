#pragma once

#include "ref_model/OrderBook.hpp"
#include "ref_model/Types.hpp"
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

class OrderBookManager {
public:
  explicit OrderBookManager(std::span<const std::uint16_t> stock_id_to_follow);

  [[nodiscard]] auto Process(const ItchMessage &itch_msg) noexcept
      -> std::optional<BboUpdate>;

private:
  std::vector<OrderBook> _order_books;
};