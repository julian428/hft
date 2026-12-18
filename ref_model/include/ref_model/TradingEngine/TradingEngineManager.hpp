#pragma once

#include "ref_model/OrderBook/Types.hpp"
#include "ref_model/TradingEngine/TradingEngine.hpp"
#include "ref_model/TradingEngine/Types.hpp"
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

/**
 * @brief Routes BBO snapshots and risk updates to per-stock TradingEngine
 * instances.
 */
class TradingEngineManager {
public:
  /**
   * @brief Creates one TradingEngine per (stock_id, risk_conf) pair.
   * @param[in] stock_id_and_risk_conf Initial stock IDs paired with their risk
   * configurations.
   */
  TradingEngineManager(
      std::span<const std::pair<std::uint16_t, RiskConfiguration>>
          stock_id_and_risk_conf);

  /**
   * @brief Forwards a BBO update to the matching stock's TradingEngine.
   * @param[in] bbo_update Latest top-of-book snapshot.
   * @param[in] risk_conf Optional inline risk configuration update for that
   * stock.
   * @return OrderRequest if the stock is tracked and triggers a trade;
   * otherwise std::nullopt.
   */
  auto ProcessBookUpdate(const BboUpdate &bbo_update,
                         const std::optional<RiskConfiguration> &risk_conf)
      -> std::optional<OrderRequest>;

  /**
   * @brief Updates the risk configuration for a specific tracked stock.
   * @param[in] trading_engine_stock_id Target stock locate ID.
   * @param[in] risk_conf Candidate risk configuration (ignored if invalid).
   */
  auto UpdateRiskConfiguration(const std::uint16_t trading_engine_stock_id,
                               const RiskConfiguration &risk_conf) -> void;

private:
  std::vector<TradingEngine> _trading_engines;
};
