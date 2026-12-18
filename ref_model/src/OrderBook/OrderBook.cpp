#include "ref_model/OrderBook/OrderBook.hpp"
#include "ref_model/OrderBook/Types.hpp"
#include "ref_model/Types.hpp"
#include <cstdint>
#include <map>
#include <optional>

namespace {
template <typename Comp>
auto RealiseL2Add(std::map<Price, OrderBookL2Content, Comp> &map,
                  const ItchMessage &itch_msg) noexcept -> void {
  auto [it, inserted] = map.try_emplace(
      itch_msg.price, OrderBookL2Content{itch_msg.shares, itch_msg.price});
  if (!inserted) {
    it->second.shares += itch_msg.shares;
  }
}

template <typename Comp>
auto RealiseL2Subtract(std::map<Price, OrderBookL2Content, Comp> &map,
                       const OrderBookL2Content &l2_content) noexcept -> void {
  auto it = map.find(l2_content.price);
  if (it == map.end()) {
    return;
  }

  if (l2_content.shares >= it->second.shares) {
    map.erase(it);
  } else {
    it->second.shares -= l2_content.shares;
  }
}

} // namespace

auto OrderBook::GetFollowedStockId() const noexcept -> std::uint16_t {
  return _followed_stock_id;
}

auto OrderBook::Process(const ItchMessage &itch_msg) noexcept
    -> std::optional<BboUpdate> {
  if (itch_msg.stock_id != _followed_stock_id) {
    return std::nullopt;
  }

  auto last_bbo{GetCurrentBbo()};

  switch (itch_msg.type) {
  case ItchMessage::Type::ADD:
    Add(itch_msg);
    break;
  case ItchMessage::Type::EXECUTE:
  case ItchMessage::Type::CANCEL:
    Subtract(itch_msg);
    break;
  case ItchMessage::Type::DELETE:
    Delete(itch_msg);
    break;
  case ItchMessage::Type::REPLACE:
    Replace(itch_msg);
    break;
  default:
    return std::nullopt;
  }

  auto current_bbo{std::make_optional(GetCurrentBbo())};
  if (last_bbo != current_bbo.value()) {
    return current_bbo;
  }
  return std::nullopt;
}

auto OrderBook::Add(const ItchMessage &itch_msg) noexcept -> void {
  if (itch_msg.shares == 0 || itch_msg.price == Price{0}) {
    return;
  }

  if (_order_book.find(itch_msg.order_id) != _order_book.end()) {
    return;
  }

  if (itch_msg.operation == Operation::BUY) {
    RealiseL2Add(_bid, itch_msg);
  } else {
    RealiseL2Add(_ask, itch_msg);
  }
  _order_book.insert({itch_msg.order_id,
                      OrderBookL3Content{itch_msg.order_id, itch_msg.shares,
                                         itch_msg.price, itch_msg.operation}});
}
auto OrderBook::Subtract(const ItchMessage &itch_msg) noexcept -> void {
  if (itch_msg.shares == 0) {
    return;
  }

  auto it = _order_book.find(itch_msg.order_id);
  if (it == _order_book.end()) {
    return;
  }

  if (itch_msg.shares >= it->second.shares) {
    Delete(itch_msg);
    return;
  }
  it->second.shares -= itch_msg.shares;

  const auto l2_content = OrderBookL2Content{itch_msg.shares, it->second.price};
  const Operation operation{it->second.operation};

  if (operation == Operation::BUY) {
    RealiseL2Subtract(_bid, l2_content);
  } else {
    RealiseL2Subtract(_ask, l2_content);
  }
}
auto OrderBook::Delete(const ItchMessage &itch_msg) noexcept -> void {

  auto it = _order_book.find(itch_msg.order_id);
  if (it == _order_book.end()) {
    return;
  }

  auto l2_delete_content =
      OrderBookL2Content{it->second.shares, it->second.price};
  const Operation operation{it->second.operation};

  _order_book.erase(it);

  if (operation == Operation::BUY) {
    RealiseL2Subtract(_bid, l2_delete_content);
  } else {
    RealiseL2Subtract(_ask, l2_delete_content);
  }
}

auto OrderBook::Replace(const ItchMessage &itch_msg) noexcept -> void {
  auto it = _order_book.find(itch_msg.order_id);
  if (it == _order_book.end() || itch_msg.shares == 0 ||
      itch_msg.price == Price{0} ||
      _order_book.contains(itch_msg.new_order_id) ||
      itch_msg.new_order_id == itch_msg.order_id) {
    return;
  }

  auto mutable_itch_copy = itch_msg;
  mutable_itch_copy.operation = it->second.operation;

  Delete(mutable_itch_copy);
  mutable_itch_copy.order_id = mutable_itch_copy.new_order_id;
  Add(mutable_itch_copy);
}

auto OrderBook::GetCurrentBbo() const noexcept -> BboUpdate {
  std::pair<Price, std::uint32_t> best_bid{Price{0}, 0};
  if (!_bid.empty()) {
    best_bid = {_bid.begin()->second.price, _bid.begin()->second.shares};
  }
  std::pair<Price, std::uint32_t> best_ask{Price{0}, 0};
  if (!_ask.empty()) {
    best_ask = {_ask.begin()->second.price, _ask.begin()->second.shares};
  }
  return BboUpdate{.best_bid = best_bid,
                   .best_ask = best_ask,
                   .stock_id = _followed_stock_id};
}