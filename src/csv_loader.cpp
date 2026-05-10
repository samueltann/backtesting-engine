#include "backtest/csv_loader.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace backtest {

namespace {

std::string trim(std::string value)
{
    const auto begin = std::find_if_not(value.begin(), value.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    });
    const auto end = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    }).base();

    if (begin >= end) {
        return {};
    }
    return std::string(begin, end);
}

std::string lowercase(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

std::vector<std::string> split_csv_line(const std::string& line)
{
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;

    while (std::getline(stream, field, ',')) {
        fields.push_back(trim(field));
    }

    return fields;
}

double parse_double(const std::string& value, std::size_t line_number, const std::string& column)
{
    try {
        std::size_t parsed = 0;
        const double result = std::stod(value, &parsed);
        if (parsed != value.size()) {
            throw std::invalid_argument("trailing characters");
        }
        return result;
    } catch (const std::exception&) {
        throw std::runtime_error(
            "invalid numeric value for column '" + column + "' on line " + std::to_string(line_number));
    }
}

std::size_t required_column(const std::unordered_map<std::string, std::size_t>& columns,
                            const std::string& name)
{
    const auto it = columns.find(name);
    if (it == columns.end()) {
        throw std::runtime_error("missing required CSV column '" + name + "'");
    }
    return it->second;
}

std::string field_at(const std::vector<std::string>& fields, std::size_t index)
{
    if (index >= fields.size()) {
        return {};
    }
    return fields[index];
}

} // namespace

CsvBarStream::CsvBarStream(std::istream& input, std::string default_symbol)
    : input_(&input)
    , default_symbol_(std::move(default_symbol))
{
    parse_header();
}

CsvBarStream::CsvBarStream(const std::filesystem::path& path, std::string default_symbol)
    : owned_input_(path)
    , input_(&owned_input_)
    , default_symbol_(std::move(default_symbol))
{
    if (!owned_input_) {
        throw std::runtime_error("failed to open CSV file: " + path.string());
    }

    parse_header();
}

void CsvBarStream::parse_header()
{
    std::string header_line;
    if (!std::getline(*input_, header_line)) {
        throw std::runtime_error("CSV input is empty");
    }

    const std::vector<std::string> headers = split_csv_line(header_line);
    std::unordered_map<std::string, std::size_t> columns;
    for (std::size_t i = 0; i < headers.size(); ++i) {
        columns[lowercase(headers[i])] = i;
    }

    timestamp_col_ = required_column(columns, "timestamp");
    open_col_ = required_column(columns, "open");
    high_col_ = required_column(columns, "high");
    low_col_ = required_column(columns, "low");
    close_col_ = required_column(columns, "close");
    volume_col_ = required_column(columns, "volume");

    const auto symbol_col = columns.find("symbol");
    if (symbol_col != columns.end()) {
        symbol_col_ = symbol_col->second;
    }

    line_number_ = 1;
}

std::optional<Bar> CsvBarStream::next()
{
    std::string line;
    while (std::getline(*input_, line)) {
        ++line_number_;
        if (trim(line).empty()) {
            continue;
        }

        const std::vector<std::string> fields = split_csv_line(line);
        Bar bar;
        bar.symbol = symbol_col_.has_value()
            ? field_at(fields, *symbol_col_)
            : default_symbol_;
        if (bar.symbol.empty()) {
            bar.symbol = default_symbol_;
        }
        bar.timestamp = field_at(fields, timestamp_col_);
        if (bar.timestamp.empty()) {
            throw std::runtime_error("missing timestamp on line " + std::to_string(line_number_));
        }
        if (has_last_timestamp_ && bar.timestamp < last_timestamp_) {
            throw std::runtime_error(
                "CSV timestamps must be sorted ascending; line " + std::to_string(line_number_)
                + " timestamp '" + bar.timestamp + "' is before '" + last_timestamp_ + "'");
        }

        bar.open = parse_double(field_at(fields, open_col_), line_number_, "open");
        bar.high = parse_double(field_at(fields, high_col_), line_number_, "high");
        bar.low = parse_double(field_at(fields, low_col_), line_number_, "low");
        bar.close = parse_double(field_at(fields, close_col_), line_number_, "close");
        bar.volume = parse_double(field_at(fields, volume_col_), line_number_, "volume");

        last_timestamp_ = bar.timestamp;
        has_last_timestamp_ = true;
        return bar;
    }

    return std::nullopt;
}

std::vector<Bar> read_ohlcv_csv(std::istream& input, const std::string& default_symbol)
{
    CsvBarStream stream(input, default_symbol);
    std::vector<Bar> bars;
    while (std::optional<Bar> bar = stream.next()) {
        bars.push_back(std::move(*bar));
    }
    return bars;
}

std::vector<Bar> load_ohlcv_csv(const std::filesystem::path& path, const std::string& default_symbol)
{
    CsvBarStream stream(path, default_symbol);
    std::vector<Bar> bars;
    while (std::optional<Bar> bar = stream.next()) {
        bars.push_back(std::move(*bar));
    }
    return bars;
}

} // namespace backtest
