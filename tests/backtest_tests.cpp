#include "backtest/csv_loader.hpp"
#include "backtest/engine.hpp"
#include "backtest/event_queue.hpp"
#include "backtest/strategy.hpp"

#include <cmath>
#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace {

int tests_run = 0;

void require(bool condition, const std::string& message)
{
    ++tests_run;
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void require_near(double actual, double expected, double tolerance, const std::string& message)
{
    ++tests_run;
    if (std::abs(actual - expected) > tolerance) {
        throw std::runtime_error(
            message + ": expected " + std::to_string(expected) + ", got " + std::to_string(actual));
    }
}

class BuyThenSellStrategy final : public backtest::Strategy {
public:
    void on_bar(const backtest::Bar& bar, backtest::StrategyContext& context) override
    {
        ++bar_count_;
        if (bar_count_ == 1) {
            context.submit_order(bar.symbol, backtest::OrderSide::Buy, 10.0);
        } else if (bar_count_ == 3) {
            context.submit_order(bar.symbol, backtest::OrderSide::Sell, 10.0);
        }
    }

private:
    int bar_count_ = 0;
};

class CrossSymbolStrategy final : public backtest::Strategy {
public:
    void on_bar(const backtest::Bar& bar, backtest::StrategyContext& context) override
    {
        if (!submitted_ && bar.symbol == "AAA" && bar.timestamp == "2024-01-01") {
            context.submit_order("BBB", backtest::OrderSide::Buy, 1.0);
            submitted_ = true;
        }
    }

private:
    bool submitted_ = false;
};

void test_csv_loader_streams_sorted_rows_and_uses_default_symbol()
{
    std::istringstream input(
        "timestamp,open,high,low,close,volume\n"
        "2024-01-01,10,11,9,10.5,800\n"
        "2024-01-03,12,13,11,12.5,1000\n");

    const std::vector<backtest::Bar> bars = backtest::read_ohlcv_csv(input, "ABC");
    require(bars.size() == 2, "expected two parsed bars");
    require(bars[0].timestamp == "2024-01-01", "expected first sorted timestamp");
    require(bars[0].symbol == "ABC", "expected default symbol");
    require_near(bars[1].close, 12.5, 1e-9, "expected close value");
}

void test_csv_stream_rejects_unsorted_timestamps()
{
    std::istringstream input(
        "timestamp,open,high,low,close,volume\n"
        "2024-01-02,10,10,10,10,1000\n"
        "2024-01-01,11,11,11,11,1000\n");

    backtest::CsvBarStream stream(input, "ABC");
    require(stream.next().has_value(), "expected first row to parse");

    bool rejected = false;
    try {
        (void)stream.next();
    } catch (const std::runtime_error&) {
        rejected = true;
    }

    require(rejected, "expected unsorted timestamp rejection");
}

void test_event_queue_orders_by_timestamp_priority_and_sequence()
{
    backtest::EventQueue queue;
    queue.push("2024-01-02", backtest::MarketEvent{backtest::Bar{.symbol = "ABC", .timestamp = "2024-01-02"}});
    queue.push("2024-01-01", backtest::OrderEvent{backtest::Order{.id = 1, .symbol = "ABC"}});
    queue.push("2024-01-01", backtest::FillEvent{backtest::Fill{.order_id = 1, .symbol = "ABC"}});

    const backtest::Event first = queue.pop();
    const backtest::Event second = queue.pop();
    const backtest::Event third = queue.pop();

    require(std::holds_alternative<backtest::FillEvent>(first.payload), "fill should lead same timestamp");
    require(std::holds_alternative<backtest::OrderEvent>(second.payload), "order should follow fill");
    require(std::holds_alternative<backtest::MarketEvent>(third.payload), "later market event should be last");
}

void test_engine_runs_buy_then_sell_flow()
{
    const std::vector<backtest::Bar> bars = {
        {.symbol = "ABC", .timestamp = "2024-01-01", .open = 10.0, .high = 11.0, .low = 9.0, .close = 10.0, .volume = 1000.0},
        {.symbol = "ABC", .timestamp = "2024-01-02", .open = 11.0, .high = 12.0, .low = 10.0, .close = 12.0, .volume = 1000.0},
        {.symbol = "ABC", .timestamp = "2024-01-03", .open = 12.0, .high = 13.0, .low = 11.0, .close = 13.0, .volume = 1000.0},
        {.symbol = "ABC", .timestamp = "2024-01-04", .open = 14.0, .high = 15.0, .low = 13.0, .close = 14.0, .volume = 1000.0},
    };

    backtest::EngineConfig config;
    config.starting_cash = 1000.0;
    config.execution.commission_per_trade = 1.0;

    BuyThenSellStrategy strategy;
    backtest::BacktestEngine engine(config);
    const backtest::BacktestResult result = engine.run(bars, strategy);

    require(result.trade_count == 2, "expected buy and sell fills");
    require(result.rejected_order_count == 0, "expected no rejected orders");
    require(result.pending_order_count == 0, "expected no pending orders");
    require_near(result.final_equity, 1028.0, 1e-9, "expected final equity");
    require_near(result.total_return, 0.028, 1e-9, "expected total return");
}

void test_engine_rejects_insufficient_cash()
{
    const std::vector<backtest::Bar> bars = {
        {.symbol = "ABC", .timestamp = "2024-01-01", .open = 10.0, .high = 10.0, .low = 10.0, .close = 10.0, .volume = 1000.0},
        {.symbol = "ABC", .timestamp = "2024-01-02", .open = 100.0, .high = 100.0, .low = 100.0, .close = 100.0, .volume = 1000.0},
    };

    backtest::BuyAndHoldStrategy strategy(2.0);
    backtest::BacktestEngine engine(backtest::EngineConfig{.starting_cash = 100.0});
    const backtest::BacktestResult result = engine.run(bars, strategy);

    require(result.trade_count == 0, "expected no fills");
    require(result.rejected_order_count == 1, "expected rejected buy order");
    require_near(result.final_equity, 100.0, 1e-9, "expected unchanged equity");
}

void test_same_timestamp_cross_symbol_order_cannot_fill_until_later_timestamp()
{
    const std::vector<backtest::Bar> bars = {
        {.symbol = "AAA", .timestamp = "2024-01-01", .open = 10.0, .high = 10.0, .low = 10.0, .close = 10.0, .volume = 1000.0},
        {.symbol = "BBB", .timestamp = "2024-01-01", .open = 100.0, .high = 100.0, .low = 100.0, .close = 100.0, .volume = 1000.0},
        {.symbol = "BBB", .timestamp = "2024-01-02", .open = 110.0, .high = 110.0, .low = 110.0, .close = 110.0, .volume = 1000.0},
    };

    backtest::EngineConfig config;
    config.starting_cash = 1000.0;
    config.result.record_fills = true;
    config.result.record_equity_curve = true;

    CrossSymbolStrategy strategy;
    backtest::BacktestEngine engine(config);
    const backtest::BacktestResult result = engine.run(bars, strategy);

    require(result.trade_count == 1, "expected one delayed fill");
    require(result.fills.size() == 1, "expected recorded fill");
    require(result.fills[0].timestamp == "2024-01-02", "expected fill at later timestamp");
    require_near(result.fills[0].price, 110.0, 1e-9, "expected fill at later open");
    require_near(result.final_equity, 1000.0, 1e-9, "expected no look-ahead profit");
    require(result.equity_curve.size() == 2, "expected one equity point per timestamp batch");
}

void test_result_detail_recording_is_optional()
{
    const std::vector<backtest::Bar> bars = {
        {.symbol = "ABC", .timestamp = "2024-01-01", .open = 10.0, .high = 10.0, .low = 10.0, .close = 10.0, .volume = 1000.0},
        {.symbol = "ABC", .timestamp = "2024-01-02", .open = 11.0, .high = 12.0, .low = 11.0, .close = 12.0, .volume = 1000.0},
    };

    backtest::BuyAndHoldStrategy strategy(1.0);
    backtest::BacktestEngine engine(backtest::EngineConfig{.starting_cash = 1000.0});
    const backtest::BacktestResult result = engine.run(bars, strategy);

    require(result.trade_count == 1, "expected trade count to be tracked");
    require(result.fills.empty(), "expected fills not recorded by default");
    require(result.equity_curve.empty(), "expected equity curve not recorded by default");
    require_near(result.final_equity, 1001.0, 1e-9, "expected online final equity");
}

} // namespace

int main()
{
    try {
        test_csv_loader_streams_sorted_rows_and_uses_default_symbol();
        test_csv_stream_rejects_unsorted_timestamps();
        test_event_queue_orders_by_timestamp_priority_and_sequence();
        test_engine_runs_buy_then_sell_flow();
        test_engine_rejects_insufficient_cash();
        test_same_timestamp_cross_symbol_order_cannot_fill_until_later_timestamp();
        test_result_detail_recording_is_optional();
        std::cout << "All tests passed (" << tests_run << " assertions)\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Test failed: " << error.what() << '\n';
        return 1;
    }
}
