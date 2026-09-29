//
// Created by rohit on 8/19/26.
//
#include <slipstream/csv_parser.h>
#include <slipstream/market_types.h>
#include <slipstream/price.h>
#include <slipstream/timestamp.h>
#include <sstream>

#include "slipstream/price.h"

std::vector<std::string> CSVParser::split(const std::string &line) {
    std::vector<std::string> columns;
    std::stringstream ss(line);

    std::string token;

    while (std::getline(ss, token, ',')) {
        columns.push_back(token);
    }
    return columns;
};

bool CSVParser::is_quote(const std::vector<std::string>& columns)
{
    return columns.size() > 1 && columns[1] == "Q";
}

bool CSVParser::is_trade(const std::vector<std::string>& columns)
{
    return columns.size() > 1 && columns[1] == "T";
}

Quote CSVParser::parse_quote(const std::vector<std::string>& columns)
{
    Quote quote;

    quote.timestamp = parseTimestamp(columns[0]);
    quote.symbol = columns[2];
    quote.bidPrice = parsePrice(columns[3]);
    quote.bidQty = static_cast<std::uint32_t>(std::stoul(columns[4]));
    quote.askPrice = parsePrice(columns[5]);
    quote.askQty = static_cast<std::uint32_t>(std::stoul(columns[6]));

    return quote;
}

Trade CSVParser::parse_trade(const std::vector<std::string>& columns)
{
    Trade trade;

    trade.timestamp = parseTimestamp(columns[0]);
    trade.symbol = columns[2];
    trade.price = parsePrice(columns[7]);
    trade.qty = static_cast<std::uint32_t>(std::stoul(columns[8]));
    trade.aggressor = '?';
    trade.id = 0;

    return trade;
}