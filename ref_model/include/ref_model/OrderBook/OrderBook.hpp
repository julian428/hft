#pragma once

#include "ref_model/OrderBook/Types.hpp"
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <unordered_map>

/**
 * @brief Golden L2/L3 order book for a single tracked stock.
 *
 * Maintains active orders by OrderId (L3) alongside sorted bid/ask price
 * levels (L2) and emits BboUpdate whenever the top-of-book changes.
 */
class OrderBook {
public:
  /**
   * @brief Constructs an empty order book bound to a single stock ID.
   * @param[in] followed_stock_id Stock locate ID accepted by this book.
   */
  explicit OrderBook(std::uint16_t followed_stock_id)
      : _followed_stock_id{followed_stock_id} {};

  /**
   * @brief Applies an ITCH message to the book if it matches the tracked stock.
   * @param[in] itch_msg Decoded ITCH message to process.
   * @return Updated BBO if top-of-book changed, or std::nullopt otherwise.
   */
  [[nodiscard]] auto Process(const ItchMessage &itch_msg) noexcept
      -> std::optional<BboUpdate>;

  /**
   * @brief Returns the stock locate ID tracked by this order book.
   * @return Tracked stock ID.
   */
  [[nodiscard]] auto GetFollowedStockId() const noexcept -> std::uint16_t;

private:
  std::uint16_t _followed_stock_id;
  std::map<Price, OrderBookL2Content, std::greater<>> _bid;
  std::map<Price, OrderBookL2Content> _ask;
  std::unordered_map<OrderId, OrderBookL3Content> _order_book;

  auto Add(const ItchMessage &itch_msg) noexcept -> void;
  auto Subtract(const ItchMessage &itch_msg) noexcept -> void;
  auto Delete(const ItchMessage &itch_msg) noexcept -> void;
  auto Replace(const ItchMessage &itch_msg) noexcept -> void;
  auto GetCurrentBbo() const noexcept -> BboUpdate;
};