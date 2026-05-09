#include "backtest/portfolio.hpp"

#include <cmath>

namespace backtest {

namespace {

constexpr double kEpsilon = 1e-9;

bool nearly_zero(double value)
{
    return std::abs(value) < kEpsilon;
}

} // namespace

Portfolio::Portfolio(double starting_cash)
    : starting_cash_(starting_cash)
    , cash_(starting_cash)
{
}

void Portfolio::apply_fill(const Fill& fill)
{
    Position& position = positions_[fill.symbol];
    position.last_price = fill.price;

    if (fill.side == OrderSide::Buy) {
        const double existing_cost = position.average_price * position.quantity;
        const double added_cost = fill.price * fill.quantity;
        const double new_quantity = position.quantity + fill.quantity;

        position.average_price = nearly_zero(new_quantity)
            ? 0.0
            : (existing_cost + added_cost) / new_quantity;
        position.quantity = new_quantity;
        cash_ -= added_cost + fill.commission;
        return;
    }

    const double sell_quantity = fill.quantity;
    const double proceeds = fill.price * sell_quantity;
    realized_pnl_ += (fill.price - position.average_price) * sell_quantity - fill.commission;
    position.quantity -= sell_quantity;
    cash_ += proceeds - fill.commission;

    if (nearly_zero(position.quantity)) {
        position.quantity = 0.0;
        position.average_price = 0.0;
    }
}

void Portfolio::mark_to_market(const std::string& symbol, double price)
{
    Position& position = positions_[symbol];
    position.last_price = price;
}

double Portfolio::starting_cash() const
{
    return starting_cash_;
}

double Portfolio::cash() const
{
    return cash_;
}

double Portfolio::equity() const
{
    double total = cash_;
    for (const auto& [_, position] : positions_) {
        total += position.quantity * position.last_price;
    }
    return total;
}

double Portfolio::realized_pnl() const
{
    return realized_pnl_;
}

double Portfolio::position_quantity(const std::string& symbol) const
{
    const auto it = positions_.find(symbol);
    if (it == positions_.end()) {
        return 0.0;
    }
    return it->second.quantity;
}

const std::unordered_map<std::string, Position>& Portfolio::positions() const
{
    return positions_;
}

} // namespace backtest

