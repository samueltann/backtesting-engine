#pragma once

#include "backtest/portfolio.hpp"
#include "backtest/types.hpp"

#include <vector>

namespace backtest {

struct ExecutionConfig {
    double commission_per_trade = 0.0;
    double slippage_bps = 0.0;
    bool allow_short = false;
};

struct ExecutionBatch {
    std::vector<Fill> fills;
    std::vector<Order> rejected_orders;
};

class ExecutionSimulator {
public:
    explicit ExecutionSimulator(ExecutionConfig config);

    void submit_order(Order order);
    ExecutionBatch execute_pending_at_open(const std::vector<Bar>& bars,
                                           const Timestamp& current_timestamp,
                                           const Portfolio& portfolio);
    ExecutionBatch execute_pending_at_open(const Bar& bar, const Portfolio& portfolio);

    [[nodiscard]] std::size_t pending_order_count() const;

private:
    [[nodiscard]] double fill_price(const Bar& bar, OrderSide side) const;

    ExecutionConfig config_;
    std::vector<Order> pending_orders_;
};

} // namespace backtest
