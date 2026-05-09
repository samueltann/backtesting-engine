#include "backtest/engine.hpp"

#include "backtest/event_queue.hpp"

#include <algorithm>
#include <stdexcept>
#include <type_traits>
#include <variant>

namespace backtest {

namespace {

double compute_max_drawdown(const std::vector<EquityPoint>& equity_curve)
{
    double peak = 0.0;
    double max_drawdown = 0.0;

    for (const EquityPoint& point : equity_curve) {
        peak = std::max(peak, point.equity);
        if (peak <= 0.0) {
            continue;
        }
        const double drawdown = (peak - point.equity) / peak;
        max_drawdown = std::max(max_drawdown, drawdown);
    }

    return max_drawdown;
}

} // namespace

BacktestEngine::BacktestEngine(EngineConfig config)
    : config_(config)
{
    if (config_.starting_cash < 0.0) {
        throw std::invalid_argument("starting cash must be non-negative");
    }
}

BacktestResult BacktestEngine::run(const std::vector<Bar>& bars, Strategy& strategy)
{
    Portfolio portfolio(config_.starting_cash);
    ExecutionSimulator execution(config_.execution);
    EventQueue event_queue;
    OrderId next_order_id = 1;

    BacktestResult result;
    result.starting_cash = config_.starting_cash;

    for (const Bar& bar : bars) {
        ExecutionBatch batch = execution.execute_pending_at_open(bar, portfolio);
        result.rejected_order_count += batch.rejected_orders.size();

        for (Fill& fill : batch.fills) {
            event_queue.push(fill.timestamp, FillEvent{std::move(fill)});
        }

        event_queue.push(bar.timestamp, MarketEvent{bar});

        while (!event_queue.empty()) {
            Event event = event_queue.pop();

            std::visit([&](auto&& payload) {
                using Payload = std::decay_t<decltype(payload)>;

                if constexpr (std::is_same_v<Payload, FillEvent>) {
                    portfolio.apply_fill(payload.fill);
                    result.fills.push_back(payload.fill);
                    result.trade_count += 1;
                } else if constexpr (std::is_same_v<Payload, MarketEvent>) {
                    portfolio.mark_to_market(payload.bar.symbol, payload.bar.close);
                    StrategyContext context(
                        portfolio,
                        event_queue,
                        payload.bar.timestamp,
                        next_order_id);
                    strategy.on_bar(payload.bar, context);
                } else if constexpr (std::is_same_v<Payload, OrderEvent>) {
                    execution.submit_order(std::move(payload.order));
                }
            }, event.payload);
        }

        result.equity_curve.push_back(EquityPoint{bar.timestamp, portfolio.equity()});
    }

    result.pending_order_count = execution.pending_order_count();
    result.final_equity = result.equity_curve.empty()
        ? portfolio.equity()
        : result.equity_curve.back().equity;
    result.total_return = result.starting_cash == 0.0
        ? 0.0
        : (result.final_equity - result.starting_cash) / result.starting_cash;
    result.max_drawdown = compute_max_drawdown(result.equity_curve);
    return result;
}

} // namespace backtest
