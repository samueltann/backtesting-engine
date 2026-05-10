#pragma once

#include "backtest/bar_stream.hpp"
#include "backtest/types.hpp"

#include <filesystem>
#include <fstream>
#include <iosfwd>
#include <optional>
#include <string>
#include <vector>

namespace backtest {

class CsvBarStream final : public BarStream {
public:
    CsvBarStream(std::istream& input, std::string default_symbol);
    CsvBarStream(const std::filesystem::path& path, std::string default_symbol);

    CsvBarStream(const CsvBarStream&) = delete;
    CsvBarStream& operator=(const CsvBarStream&) = delete;

    std::optional<Bar> next() override;

private:
    void parse_header();

    std::ifstream owned_input_;
    std::istream* input_ = nullptr;
    std::string default_symbol_;
    std::size_t timestamp_col_ = 0;
    std::size_t open_col_ = 0;
    std::size_t high_col_ = 0;
    std::size_t low_col_ = 0;
    std::size_t close_col_ = 0;
    std::size_t volume_col_ = 0;
    std::optional<std::size_t> symbol_col_;
    Timestamp last_timestamp_;
    bool has_last_timestamp_ = false;
    std::size_t line_number_ = 0;
};

std::vector<Bar> read_ohlcv_csv(std::istream& input, const std::string& default_symbol);
std::vector<Bar> load_ohlcv_csv(const std::filesystem::path& path, const std::string& default_symbol);

} // namespace backtest
