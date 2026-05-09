#pragma once

#include "backtest/types.hpp"

#include <filesystem>
#include <iosfwd>
#include <string>
#include <vector>

namespace backtest {

std::vector<Bar> read_ohlcv_csv(std::istream& input, const std::string& default_symbol);
std::vector<Bar> load_ohlcv_csv(const std::filesystem::path& path, const std::string& default_symbol);

} // namespace backtest

