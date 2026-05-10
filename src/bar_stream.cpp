#include "backtest/bar_stream.hpp"

namespace backtest {

VectorBarStream::VectorBarStream(const std::vector<Bar>& bars)
    : bars_(bars)
{
}

std::optional<Bar> VectorBarStream::next()
{
    if (index_ >= bars_.size()) {
        return std::nullopt;
    }

    return bars_[index_++];
}

} // namespace backtest

