#include "backtest/event_queue.hpp"

#include <stdexcept>
#include <utility>

namespace backtest {

void EventQueue::push(Timestamp timestamp, EventPayload payload)
{
    const int priority = priority_for(payload);
    events_.push(Event{std::move(timestamp), priority, next_sequence_++, std::move(payload)});
}

bool EventQueue::empty() const
{
    return events_.empty();
}

std::size_t EventQueue::size() const
{
    return events_.size();
}

Event EventQueue::pop()
{
    if (events_.empty()) {
        throw std::runtime_error("cannot pop from an empty event queue");
    }

    Event event = events_.top();
    events_.pop();
    return event;
}

bool EventQueue::EventComparator::operator()(const Event& lhs, const Event& rhs) const
{
    if (lhs.timestamp != rhs.timestamp) {
        return lhs.timestamp > rhs.timestamp;
    }
    if (lhs.priority != rhs.priority) {
        return lhs.priority > rhs.priority;
    }
    return lhs.sequence > rhs.sequence;
}

int EventQueue::priority_for(const EventPayload& payload)
{
    if (std::holds_alternative<FillEvent>(payload)) {
        return 0;
    }
    if (std::holds_alternative<MarketEvent>(payload)) {
        return 1;
    }
    if (std::holds_alternative<OrderEvent>(payload)) {
        return 2;
    }
    return 3;
}

} // namespace backtest

