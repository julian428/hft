#pragma once

#include "ref_model/OrderBook/OrderBook.hpp"
#include "ref_model/OrderBook/Types.hpp"
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

/**
 * @brief Routes incoming ITCH messages to per-stock OrderBook instances.
 */
class OrderBookManager {
public:
  /**
   * @brief Creates one OrderBook per stock ID in the provided span.
   * @param[in] stock_id_to_follow List of stock locate IDs to track.
   */
  explicit OrderBookManager(std::span<const std::uint16_t> stock_id_to_follow);

  /**
   * @brief Dispatches an ITCH message to the matching stock's OrderBook.
   * @param[in] itch_msg Incoming ITCH message.
   * @return Updated BBO if the stock is tracked and its BBO changed; otherwise
   * std::nullopt.
   */
  [[nodiscard]] auto ProcessMessage(const ItchMessage &itch_msg) noexcept
      -> std::optional<BboUpdate>;

private:
  std::vector<OrderBook> _order_books;
};