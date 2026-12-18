#pragma once

#include "ref_model/OrderBook/Types.hpp"
#include "ref_model/TradingEngine/Types.hpp"
#include <cstdint>
#include <optional>
class TradingEngine {
public:
  TradingEngine(RiskConfiguration risk_conf, std::uint16_t stock_to_follow);

  [[nodiscard]] auto
  Process(const BboUpdate &bbo_update,
          const std::optional<RiskConfiguration> &risk_conf=std::nullopt) noexcept
      -> std::optional<OrderRequest>;

  [[nodiscard]] auto GetFollowedStockId() const noexcept -> std::uint16_t;

  auto UpdateRiskConfiguration(const RiskConfiguration &risk_conf) noexcept
      -> void;

private:
  RiskConfiguration _risk_configuration;
  std::uint32_t _current_number_of_shares{};
  std::uint16_t _followed_stock;

  [[nodiscard]] auto CheckBuy(const BboUpdate &bbo_update) noexcept
      -> std::optional<OrderRequest>;
  [[nodiscard]] auto CheckSell(const BboUpdate &bbo_update) noexcept
      -> std::optional<OrderRequest>;
  [[nodiscard]] auto
  isValidRiskConfiguration(const RiskConfiguration &risk_conf) const noexcept
      -> bool;
};