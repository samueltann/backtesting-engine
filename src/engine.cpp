#include "backtest/engine.hpp"

#include "backtest/event_queue.hpp"

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>

namespace backtest {

namespace {

class TimestampBatcher {
public:
    explicit TimestampBatcher(BarStream& stream)
        : stream_(stream)
    {
    }

    std::optional<std::vector<Bar>> next_batch()
    {
        std::optional<Bar> first = take_next_bar();
        if (!first.has_value()) {
            return std::nullopt;
        }

        const Timestamp timestamp = first->timestamp;
        if (has_last_timestamp_ && timestamp < last_timestamp_) {
            throw std::runtime_error(
                "bar stream timestamps must be sorted ascending; timestamp '" + timestamp
                + "' is before '" + last_timestamp_ + "'");
        }

        std::vector<Bar> batch;
        batch.push_back(std::move(*first));

        while (std::optional<Bar> bar = stream_.next()) {
            if (bar->timestamp < timestamp) {
                throw std::runtime_error(
                    "bar stream timestamps must be sorted ascending; timestamp '" + bar->timestamp
                    + "' is before '" + timestamp + "'");
            }
            if (bar->timestamp != timestamp) {
                buffered_bar_ = std::move(*bar);
                break;
            }
            batch.push_back(std::move(*bar));
        }

        last_timestamp_ = timestamp;
        has_last_timestamp_ = true;
        return batch;
    }

private:
    std::optional<Bar> take_next_bar()
    {
        if (buffered_bar_.has_value()) {
            std::optional<Bar> bar = std::move(buffered_bar_);
            buffered_bar_.reset();
            return bar;
        }

        return stream_.next();
    }

    BarStream& stream_;
    std::optional<Bar> buffered_bar_;
    Timestamp last_timestamp_;
    bool has_last_timestamp_ = false;
};

} // namespace

BacktestEngine::BacktestEngine(EngineConfig config)
    : config_(config)
{
    if (config_.starting_cash < 0.0) {
        throw std::invalid_argument("starting cash must be non-negative");
    }
}

BacktestResult BacktestEngine::run(BarStream& stream, Strategy& strategy)
{
    Portfolio portfolio(config_.starting_cash);
    ExecutionSimulator execution(config_.execution);
    EventQueue event_queue;
    OrderId next_order_id = 1;
    TimestampBatcher batcher(stream);

    BacktestResult result;
    result.starting_cash = config_.starting_cash;

    bool has_equity_peak = false;
    double equity_peak = 0.0;

    auto observe_equity = [&](const Timestamp& timestamp) {
        const double equity = portfolio.equity();
        if (!has_equity_peak) {
            equity_peak = equity;
            has_equity_peak = true;
        } else {
            equity_peak = std::max(equity_peak, equity);
        }

        if (equity_peak > 0.0) {
            result.max_drawdown = std::max(result.max_drawdown, (equity_peak - equity) / equity_peak);
        }

        if (config_.result.record_equity_curve) {
            result.equity_curve.push_back(EquityPoint{timestamp, equity});
        }
        result.final_equity = equity;
    };

    auto drain_events = [&]() {
        while (!event_queue.empty()) {
            Event event = event_queue.pop();

            std::visit([&](auto&& payload) {
                using Payload = std::decay_t<decltype(payload)>;

                if constexpr (std::is_same_v<Payload, FillEvent>) {
                    portfolio.apply_fill(payload.fill);
                    if (config_.result.record_fills) {
                        result.fills.push_back(payload.fill);
                    }
                    result.trade_count += 1;
                } else if constexpr (std::is_same_v<Payload, MarketEvent>) {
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
    };

    while (std::optional<std::vector<Bar>> batch = batcher.next_batch()) {
        const Timestamp current_timestamp = batch->front().timestamp;
        ExecutionBatch execution_batch = execution.execute_pending_at_open(
            *batch,
            current_timestamp,
            portfolio);
        result.rejected_order_count += execution_batch.rejected_orders.size();

        for (Fill& fill : execution_batch.fills) {
            event_queue.push(fill.timestamp, FillEvent{std::move(fill)});
        }
        drain_events();

        for (const Bar& bar : *batch) {
            portfolio.mark_to_market(bar.symbol, bar.close);
        }

        for (const Bar& bar : *batch) {
            event_queue.push(current_timestamp, MarketEvent{bar});
        }
        drain_events();

        observe_equity(current_timestamp);
    }

    result.pending_order_count = execution.pending_order_count();
    if (!has_equity_peak) {
        result.final_equity = portfolio.equity();
    }
    result.total_return = result.starting_cash == 0.0
        ? 0.0
        : (result.final_equity - result.starting_cash) / result.starting_cash;
    return result;
}

BacktestResult BacktestEngine::run(const std::vector<Bar>& bars, Strategy& strategy)
{
    VectorBarStream stream(bars);
    return run(stream, strategy);
}

} // namespace backtest
