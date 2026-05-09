#include "backtest/strategy.hpp"

#include <utility>

namespace backtest {

StrategyContext::StrategyContext(const Portfolio& portfolio,
                                 EventQueue& event_queue,
                                 Timestamp timestamp,
                                 OrderId& next_order_id)
    : portfolio_(portfolio)
    , event_queue_(event_queue)
    , timestamp_(std::move(timestamp))
    , next_order_id_(next_order_id)
{
}

void StrategyContext::submit_order(std::string symbol, OrderSide side, double quantity)
{
    Order order{
        next_order_id_++,
        timestamp_,
        std::move(symbol),
        side,
        quantity,
    };
    event_queue_.push(timestamp_, OrderEvent{std::move(order)});
}

const Portfolio& StrategyContext::portfolio() const
{
    return portfolio_;
}

BuyAndHoldStrategy::BuyAndHoldStrategy(double quantity)
    : quantity_(quantity)
{
}

void BuyAndHoldStrategy::on_bar(const Bar& bar, StrategyContext& context)
{
    if (submitted_) {
        return;
    }

    context.submit_order(bar.symbol, OrderSide::Buy, quantity_);
    submitted_ = true;
}

} // namespace backtest

