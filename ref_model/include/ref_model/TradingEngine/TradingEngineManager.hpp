#pragma once

#include "ref_model/OrderBook/Types.hpp"
#include "ref_model/TradingEngine/TradingEngine.hpp"
#include "ref_model/TradingEngine/Types.hpp"
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

class TradinigEngineManager {
public:
  TradinigEngineManager(
      std::span<const std::pair<std::uint16_t, RiskConfiguration>>
          stock_id_and_risk_conf);

  auto ProcessBookUpdate(const BboUpdate &bbo_update,
                         const std::optional<RiskConfiguration> &risk_conf)
      -> std::optional<OrderRequest>;

  auto UpdateRiskConfiguration(const std::uint16_t trading_engine_stock_id,
                               const RiskConfiguration risk_conf) -> void;

private:
  std::vector<TradingEngine> _trading_engins;
};
