#include "ref_model/OrderBookManager.hpp"
#include "ref_model/OrderBook.hpp"
#include <optional>

OrderBookManager::OrderBookManager(
    std::span<const std::uint16_t> stock_id_to_follow) {
        _order_books.reserve(stock_id_to_follow.size());
  for (auto stock_id : stock_id_to_follow) {
    _order_books.emplace_back(OrderBook{stock_id});
  }
}

[[nodiscard]] auto
OrderBookManager::Process(const ItchMessage &itch_msg) noexcept
    -> std::optional<BboUpdate> {
  for (auto &order_book : _order_books) {
    if (order_book.GetFollowedStockId() == itch_msg.stock_id) {
      return order_book.Process(itch_msg);
    }
  }
  return std::nullopt;
}