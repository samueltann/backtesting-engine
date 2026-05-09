#pragma once

#include "backtest/types.hpp"

#include <string>
#include <unordered_map>

namespace backtest {

struct Position {
    double quantity = 0.0;
    double average_price = 0.0;
    double last_price = 0.0;
};

class Portfolio {
public:
    explicit Portfolio(double starting_cash);

    void apply_fill(const Fill& fill);
    void mark_to_market(const std::string& symbol, double price);

    [[nodiscard]] double starting_cash() const;
    [[nodiscard]] double cash() const;
    [[nodiscard]] double equity() const;
    [[nodiscard]] double realized_pnl() const;
    [[nodiscard]] double position_quantity(const std::string& symbol) const;
    [[nodiscard]] const std::unordered_map<std::string, Position>& positions() const;

private:
    double starting_cash_ = 0.0;
    double cash_ = 0.0;
    double realized_pnl_ = 0.0;
    std::unordered_map<std::string, Position> positions_;
};

} // namespace backtest

