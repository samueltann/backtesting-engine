#include "backtest/execution.hpp"

#include <unordered_map>
#include <utility>

namespace backtest {

ExecutionSimulator::ExecutionSimulator(ExecutionConfig config)
    : config_(config)
{
}

void ExecutionSimulator::submit_order(Order order)
{
    pending_orders_.push_back(std::move(order));
}

ExecutionBatch ExecutionSimulator::execute_pending_at_open(const std::vector<Bar>& bars,
                                                           const Timestamp& current_timestamp,
                                                           const Portfolio& portfolio)
{
    ExecutionBatch batch;
    std::vector<Order> remaining;
    std::unordered_map<std::string, const Bar*> bars_by_symbol;
    double simulated_cash = portfolio.cash();
    std::unordered_map<std::string, double> simulated_position_delta;

    for (const Bar& bar : bars) {
        bars_by_symbol[bar.symbol] = &bar;
    }

    for (const Order& order : pending_orders_) {
        if (order.submitted_at >= current_timestamp) {
            remaining.push_back(order);
            continue;
        }

        const auto bar_it = bars_by_symbol.find(order.symbol);
        if (bar_it == bars_by_symbol.end()) {
            remaining.push_back(order);
            continue;
        }

        const Bar& bar = *bar_it->second;
        const double price = fill_price(bar, order.side);
        const double commission = config_.commission_per_trade;
        const double quantity = order.quantity;
        const double current_quantity = portfolio.position_quantity(order.symbol)
            + simulated_position_delta[order.symbol];

        if (quantity <= 0.0) {
            batch.rejected_orders.push_back(order);
            continue;
        }

        if (order.side == OrderSide::Buy) {
            const double total_cost = price * quantity + commission;
            if (simulated_cash + 1e-9 < total_cost) {
                batch.rejected_orders.push_back(order);
                continue;
            }

            simulated_cash -= total_cost;
            simulated_position_delta[order.symbol] += quantity;
        } else {
            if (!config_.allow_short && current_quantity + 1e-9 < quantity) {
                batch.rejected_orders.push_back(order);
                continue;
            }

            simulated_cash += price * quantity - commission;
            simulated_position_delta[order.symbol] -= quantity;
        }

        batch.fills.push_back(Fill{
            order.id,
            bar.timestamp,
            order.symbol,
            order.side,
            quantity,
            price,
            commission,
        });
    }

    pending_orders_ = std::move(remaining);
    return batch;
}

ExecutionBatch ExecutionSimulator::execute_pending_at_open(const Bar& bar, const Portfolio& portfolio)
{
    return execute_pending_at_open(std::vector<Bar>{bar}, bar.timestamp, portfolio);
}

std::size_t ExecutionSimulator::pending_order_count() const
{
    return pending_orders_.size();
}

double ExecutionSimulator::fill_price(const Bar& bar, OrderSide side) const
{
    const double slippage = config_.slippage_bps / 10000.0;
    if (side == OrderSide::Buy) {
        return bar.open * (1.0 + slippage);
    }
    return bar.open * (1.0 - slippage);
}

} // namespace backtest
