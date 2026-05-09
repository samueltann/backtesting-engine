#pragma once

#include "backtest/types.hpp"

#include <cstdint>
#include <variant>

namespace backtest {

struct MarketEvent {
    Bar bar;
};

struct OrderEvent {
    Order order;
};

struct FillEvent {
    Fill fill;
};

using EventPayload = std::variant<FillEvent, MarketEvent, OrderEvent>;

struct Event {
    Timestamp timestamp;
    int priority = 0;
    std::uint64_t sequence = 0;
    EventPayload payload;
};

} // namespace backtest

