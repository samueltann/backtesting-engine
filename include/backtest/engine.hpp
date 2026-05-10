#pragma once

#include "backtest/bar_stream.hpp"
#include "backtest/execution.hpp"
#include "backtest/portfolio.hpp"
#include "backtest/strategy.hpp"
#include "backtest/types.hpp"

#include <vector>

namespace backtest {

struct EngineConfig {
    double starting_cash = 100000.0;
    ExecutionConfig execution;
    ResultConfig result;
};

class BacktestEngine {
public:
    explicit BacktestEngine(EngineConfig config);

    BacktestResult run(BarStream& stream, Strategy& strategy);
    BacktestResult run(const std::vector<Bar>& bars, Strategy& strategy);

private:
    EngineConfig config_;
};

} // namespace backtest
