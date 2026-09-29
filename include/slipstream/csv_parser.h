//
// Created by rohit on 8/19/26.
//

#pragma once
#include <vector>
#include <slipstream/market_types.h>

class CSVParser {
    public:
    static std::vector<std::string> split(const std::string& line);

    static bool is_quote(const std::vector<std::string>& columns);
    static bool is_trade(const std::vector<std::string>& columns);

    static Quote parse_quote(const std::vector<std::string>& columns);
    static Trade parse_trade(const std::vector<std::string>& columns);
};
