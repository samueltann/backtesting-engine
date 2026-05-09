#pragma once

#include "backtest/events.hpp"

#include <queue>
#include <vector>

namespace backtest {

class EventQueue {
public:
    void push(Timestamp timestamp, EventPayload payload);
    [[nodiscard]] bool empty() const;
    [[nodiscard]] std::size_t size() const;
    Event pop();

private:
    struct EventComparator {
        bool operator()(const Event& lhs, const Event& rhs) const;
    };

    static int priority_for(const EventPayload& payload);

    std::priority_queue<Event, std::vector<Event>, EventComparator> events_;
    std::uint64_t next_sequence_ = 0;
};

} // namespace backtest

