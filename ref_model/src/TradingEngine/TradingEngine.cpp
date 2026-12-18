#include "ref_model/TradingEngine/TradingEngine.hpp"
#include "ref_model/TradingEngine/Types.hpp"
#include "ref_model/Types.hpp"
#include <algorithm>
#include <optional>

TradingEngine::TradingEngine(const RiskConfiguration &risk_conf,
                             std::uint16_t stock_to_follow)
    : _followed_stock(stock_to_follow) {
  _risk_configuration = risk_conf;
  _risk_configuration.is_valid = isValidRiskConfiguration(_risk_configuration);
}

auto TradingEngine::Process(
    const BboUpdate &bbo_update,
    const std::optional<RiskConfiguration> &risk_conf) noexcept
    -> std::optional<OrderRequest> {
  if (bbo_update.stock_id != _followed_stock) {
    return std::nullopt;
  }
  if (risk_conf.has_value()) {
    UpdateRiskConfiguration(risk_conf.value());
  }

  if (!_risk_configuration.is_valid || !_risk_configuration.trade_enable) {
    return std::nullopt;
  }

  if (bbo_update.best_ask.first > Price{0} &&
      bbo_update.best_bid.first > Price{0} &&
      bbo_update.best_ask.first <= bbo_update.best_bid.first) {
    return std::nullopt;
  }

  if (const auto &buy_result = CheckBuy(bbo_update); buy_result.has_value()) {
    return buy_result;
  }
  return CheckSell(bbo_update);
}

auto TradingEngine::GetFollowedStockId() const noexcept -> std::uint16_t {
  return _followed_stock;
}

auto TradingEngine::UpdateRiskConfiguration(
    const RiskConfiguration &risk_conf) noexcept -> void {
  if (!isValidRiskConfiguration(risk_conf)) {
    return;
  }
  _risk_configuration = risk_conf;
  _risk_configuration.is_valid = true;
}

auto TradingEngine::CheckBuy(const BboUpdate &bbo_update) noexcept
    -> std::optional<OrderRequest> {
  if (bbo_update.best_ask.first > _risk_configuration.buy_threshold ||
      _current_number_of_shares >= _risk_configuration.max_position_shares ||
      bbo_update.best_ask.first == Price{0} ||
      bbo_update.best_ask.second == 0) {
    return std::nullopt;
  }

  auto remaining_capacity =
      _risk_configuration.max_position_shares - _current_number_of_shares;
  auto amount_can_buy =
      std::min({remaining_capacity, bbo_update.best_ask.second,
                _risk_configuration.max_order_shares});
  if (amount_can_buy >= _risk_configuration.min_order_shares) {
    _current_number_of_shares += amount_can_buy;
    return std::make_optional(OrderRequest{bbo_update.best_ask.first,
                                           amount_can_buy, bbo_update.stock_id,
                                           Operation::BUY});
  }
  return std::nullopt;
}
auto TradingEngine::CheckSell(const BboUpdate &bbo_update) noexcept
    -> std::optional<OrderRequest> {
  if (bbo_update.best_bid.first < _risk_configuration.sell_threshold ||
      _current_number_of_shares < _risk_configuration.min_order_shares ||
      bbo_update.best_bid.first == Price{0} ||
      bbo_update.best_bid.second == 0) {
    return std::nullopt;
  }
  auto amount_can_sell =
      std::min({_current_number_of_shares, bbo_update.best_bid.second,
                _risk_configuration.max_order_shares});
  if (amount_can_sell >= _risk_configuration.min_order_shares) {
    _current_number_of_shares -= amount_can_sell;
    return std::make_optional(OrderRequest{bbo_update.best_bid.first,
                                           amount_can_sell, bbo_update.stock_id,
                                           Operation::SELL});
  }
  return std::nullopt;
}

auto TradingEngine::isValidRiskConfiguration(
    const RiskConfiguration &risk_conf) const noexcept -> bool {
  return risk_conf.buy_threshold < risk_conf.sell_threshold &&
         risk_conf.sell_threshold > Price{0} &&
         risk_conf.max_order_shares > 0 && risk_conf.max_position_shares > 0 &&
         risk_conf.min_order_shares > 0;
}