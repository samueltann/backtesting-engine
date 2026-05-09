#include "backtest/csv_loader.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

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

std::vector<Bar> read_ohlcv_csv(std::istream& input, const std::string& default_symbol)
{
    std::string header_line;
    if (!std::getline(input, header_line)) {
        throw std::runtime_error("CSV input is empty");
    }

    const std::vector<std::string> headers = split_csv_line(header_line);
    std::unordered_map<std::string, std::size_t> columns;
    for (std::size_t i = 0; i < headers.size(); ++i) {
        columns[lowercase(headers[i])] = i;
    }

    const std::size_t timestamp_col = required_column(columns, "timestamp");
    const std::size_t open_col = required_column(columns, "open");
    const std::size_t high_col = required_column(columns, "high");
    const std::size_t low_col = required_column(columns, "low");
    const std::size_t close_col = required_column(columns, "close");
    const std::size_t volume_col = required_column(columns, "volume");
    const auto symbol_col = columns.find("symbol");

    std::vector<Bar> bars;
    std::string line;
    std::size_t line_number = 1;

    while (std::getline(input, line)) {
        ++line_number;
        if (trim(line).empty()) {
            continue;
        }

        const std::vector<std::string> fields = split_csv_line(line);
        Bar bar;
        bar.symbol = symbol_col == columns.end()
            ? default_symbol
            : field_at(fields, symbol_col->second);
        if (bar.symbol.empty()) {
            bar.symbol = default_symbol;
        }
        bar.timestamp = field_at(fields, timestamp_col);
        if (bar.timestamp.empty()) {
            throw std::runtime_error("missing timestamp on line " + std::to_string(line_number));
        }
        bar.open = parse_double(field_at(fields, open_col), line_number, "open");
        bar.high = parse_double(field_at(fields, high_col), line_number, "high");
        bar.low = parse_double(field_at(fields, low_col), line_number, "low");
        bar.close = parse_double(field_at(fields, close_col), line_number, "close");
        bar.volume = parse_double(field_at(fields, volume_col), line_number, "volume");
        bars.push_back(std::move(bar));
    }

    std::stable_sort(bars.begin(), bars.end(), [](const Bar& lhs, const Bar& rhs) {
        return lhs.timestamp < rhs.timestamp;
    });

    return bars;
}

std::vector<Bar> load_ohlcv_csv(const std::filesystem::path& path, const std::string& default_symbol)
{
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("failed to open CSV file: " + path.string());
    }

    return read_ohlcv_csv(input, default_symbol);
}

} // namespace backtest

