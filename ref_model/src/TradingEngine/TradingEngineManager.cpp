#include "ref_model/TradingEngine/TradingEngineManager.hpp"
#include "ref_model/TradingEngine/TradingEngine.hpp"

TradingEngineManager::TradingEngineManager(
    std::span<const std::pair<std::uint16_t, RiskConfiguration>>
        stock_id_and_risk_conf) {
  _trading_engines.reserve(stock_id_and_risk_conf.size());
  for (const auto [stock_id, risk_conf] : stock_id_and_risk_conf) {
    _trading_engines.emplace_back(TradingEngine{risk_conf, stock_id});
  }
}

auto TradingEngineManager::ProcessBookUpdate(
    const BboUpdate &bbo_update,
    const std::optional<RiskConfiguration> &risk_conf)
    -> std::optional<OrderRequest> {
  for (auto &trading_engine : _trading_engines) {
    if (trading_engine.GetFollowedStockId() == bbo_update.stock_id) {
      return trading_engine.Process(bbo_update, risk_conf);
    }
  }
  return std::nullopt;
}

auto TradingEngineManager::UpdateRiskConfiguration(
    const std::uint16_t trading_engine_stock_id,
    const RiskConfiguration risk_conf) -> void {
  for (auto &trading_engine : _trading_engines) {
    if (trading_engine.GetFollowedStockId() == trading_engine_stock_id) {
      trading_engine.UpdateRiskConfiguration(risk_conf);
    }
  }
}