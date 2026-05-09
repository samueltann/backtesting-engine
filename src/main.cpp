#include "backtest/csv_loader.hpp"
#include "backtest/engine.hpp"
#include "backtest/strategy.hpp"

#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void print_usage(const char* executable)
{
    std::cerr
        << "Usage: " << executable << " <ohlcv_csv> [starting_cash=100000] [quantity=10]\n"
        << "CSV columns: timestamp,open,high,low,close,volume with optional symbol\n";
}

double parse_double_arg(const char* value, const std::string& name)
{
    try {
        return std::stod(value);
    } catch (const std::exception&) {
        throw std::invalid_argument("invalid " + name + ": " + value);
    }
}

} // namespace

int main(int argc, char** argv)
{
    if (argc < 2 || std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h") {
        print_usage(argv[0]);
        return argc < 2 ? 1 : 0;
    }

    try {
        const std::filesystem::path csv_path = argv[1];
        const double starting_cash = argc >= 3 ? parse_double_arg(argv[2], "starting_cash") : 100000.0;
        const double quantity = argc >= 4 ? parse_double_arg(argv[3], "quantity") : 10.0;

        std::vector<backtest::Bar> bars = backtest::load_ohlcv_csv(csv_path, "TEST");
        if (bars.empty()) {
            throw std::runtime_error("CSV contained no bars");
        }

        backtest::EngineConfig config;
        config.starting_cash = starting_cash;
        config.execution.commission_per_trade = 1.0;
        config.execution.slippage_bps = 0.0;

        backtest::BuyAndHoldStrategy strategy(quantity);
        backtest::BacktestEngine engine(config);
        const backtest::BacktestResult result = engine.run(bars, strategy);

        std::cout << std::fixed << std::setprecision(2);
        std::cout << "Starting cash: " << result.starting_cash << '\n';
        std::cout << "Final equity:  " << result.final_equity << '\n';
        std::cout << "Total return:  " << result.total_return * 100.0 << "%\n";
        std::cout << "Max drawdown:  " << result.max_drawdown * 100.0 << "%\n";
        std::cout << "Trades:        " << result.trade_count << '\n';
        std::cout << "Rejected:      " << result.rejected_order_count << '\n';
        std::cout << "Pending:       " << result.pending_order_count << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
