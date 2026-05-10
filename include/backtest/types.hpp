#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace backtest {

using Timestamp = std::string;
using OrderId = std::uint64_t;

enum class OrderSide {
    Buy,
    Sell,
};

struct Bar {
    std::string symbol;
    Timestamp timestamp;
    double open = 0.0;
    double high = 0.0;
    double low = 0.0;
    double close = 0.0;
    double volume = 0.0;
};

struct Order {
    OrderId id = 0;
    Timestamp submitted_at;
    std::string symbol;
    OrderSide side = OrderSide::Buy;
    double quantity = 0.0;
};

struct Fill {
    OrderId order_id = 0;
    Timestamp timestamp;
    std::string symbol;
    OrderSide side = OrderSide::Buy;
    double quantity = 0.0;
    double price = 0.0;
    double commission = 0.0;
};

struct EquityPoint {
    Timestamp timestamp;
    double equity = 0.0;
};

struct ResultConfig {
    bool record_fills = false;
    bool record_equity_curve = false;
};

struct BacktestResult {
    double starting_cash = 0.0;
    double final_equity = 0.0;
    double total_return = 0.0;
    double max_drawdown = 0.0;
    std::size_t trade_count = 0;
    std::size_t rejected_order_count = 0;
    std::size_t pending_order_count = 0;
    std::vector<Fill> fills;
    std::vector<EquityPoint> equity_curve;
};

} // namespace backtest
