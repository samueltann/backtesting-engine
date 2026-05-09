#pragma once

#include "backtest/event_queue.hpp"
#include "backtest/portfolio.hpp"
#include "backtest/types.hpp"

namespace backtest {

class StrategyContext {
public:
    StrategyContext(const Portfolio& portfolio,
                    EventQueue& event_queue,
                    Timestamp timestamp,
                    OrderId& next_order_id);

    void submit_order(std::string symbol, OrderSide side, double quantity);

    [[nodiscard]] const Portfolio& portfolio() const;

private:
    const Portfolio& portfolio_;
    EventQueue& event_queue_;
    Timestamp timestamp_;
    OrderId& next_order_id_;
};

class Strategy {
public:
    virtual ~Strategy() = default;
    virtual void on_bar(const Bar& bar, StrategyContext& context) = 0;
};

class BuyAndHoldStrategy final : public Strategy {
public:
    explicit BuyAndHoldStrategy(double quantity);

    void on_bar(const Bar& bar, StrategyContext& context) override;

private:
    double quantity_ = 0.0;
    bool submitted_ = false;
};

} // namespace backtest

