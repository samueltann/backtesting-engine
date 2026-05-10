#pragma once

#include "backtest/types.hpp"

#include <optional>
#include <vector>

namespace backtest {

class BarStream {
public:
    virtual ~BarStream() = default;
    virtual std::optional<Bar> next() = 0;
};

class VectorBarStream final : public BarStream {
public:
    explicit VectorBarStream(const std::vector<Bar>& bars);

    std::optional<Bar> next() override;

private:
    const std::vector<Bar>& bars_;
    std::size_t index_ = 0;
};

} // namespace backtest

