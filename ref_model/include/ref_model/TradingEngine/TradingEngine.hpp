#pragma once

#include "ref_model/OrderBook/Types.hpp"
#include "ref_model/TradingEngine/Types.hpp"
#include <cstdint>
#include <optional>
/**
 * @brief Threshold-based decision and risk engine for a single tracked stock.
 *
 * Evaluates BBO updates against buy/sell thresholds and position/order limits,
 * optimistically updating held shares upon emitting an OrderRequest.
 */
class TradingEngine {
public:
  /**
   * @brief Constructs a trading engine with validated initial risk parameters.
   * @param[in] risk_conf Initial thresholds and risk limits (marked invalid if
   * checks fail).
   * @param[in] stock_to_follow Stock locate ID handled by this engine.
   */
  TradingEngine(const RiskConfiguration &risk_conf,
                std::uint16_t stock_to_follow);

  /**
   * @brief Evaluates a BBO update and optionally applies a new risk
   * configuration first.
   * @param[in] bbo_update Latest top-of-book snapshot.
   * @param[in] risk_conf Optional risk configuration update applied before
   * decision logic.
   * @return OrderRequest if trade and risk conditions are met; std::nullopt
   * otherwise.
   */
  [[nodiscard]] auto Process(
      const BboUpdate &bbo_update,
      const std::optional<RiskConfiguration> &risk_conf = std::nullopt) noexcept
      -> std::optional<OrderRequest>;

  /**
   * @brief Returns the stock locate ID handled by this engine.
   * @return Tracked stock ID.
   */
  [[nodiscard]] auto GetFollowedStockId() const noexcept -> std::uint16_t;

  /**
   * @brief Replaces the active risk configuration if it passes validation.
   * @param[in] risk_conf Candidate risk configuration (ignored if invalid).
   */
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