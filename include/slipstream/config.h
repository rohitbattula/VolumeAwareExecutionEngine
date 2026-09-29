#pragma once

#include <cstdint>
#include <string>

struct Config
{
    std::string symbol;

    std::uint32_t max_quantity;

    double participation_cap;

    std::uint64_t vwap_window_ms;

    double band_bps;

    std::string md_host;
    std::uint16_t md_port;

    std::string oe_host;
    std::uint16_t oe_port;

    std::string transport;
};

Config parse_config(int argc, char* argv[]);