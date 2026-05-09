#pragma once

#include "backtest/execution.hpp"
#include "backtest/portfolio.hpp"
#include "backtest/strategy.hpp"
#include "backtest/types.hpp"

#include <vector>

namespace backtest {

struct EngineConfig {
    double starting_cash = 100000.0;
    ExecutionConfig execution;
};

class BacktestEngine {
public:
    explicit BacktestEngine(EngineConfig config);

    BacktestResult run(const std::vector<Bar>& bars, Strategy& strategy);

private:
    EngineConfig config_;
};

} // namespace backtest

