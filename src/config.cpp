#include "slipstream/config.h"

#include <stdexcept>
#include <string>

Config parse_config(int argc, char* argv[])
{
    Config config{};

    bool has_symbol = false;
    bool has_max_quantity = false;
    bool has_participation_cap = false;
    bool has_vwap_window = false;
    bool has_band_bps = false;
    bool has_md_host = false;
    bool has_md_port = false;
    bool has_oe_host = false;
    bool has_oe_port = false;
    bool has_transport = false;

    for (int i = 1; i < argc; ++i) {

        const std::string arg = argv[i];

        if (arg == "--symbol") {

            if (i + 1 >= argc) {
                throw std::runtime_error(
                    "--symbol requires a value"
                );
            }

            config.symbol = argv[++i];

            if (config.symbol.empty()) {
                throw std::runtime_error(
                    "symbol cannot be empty"
                );
            }

            has_symbol = true;
        }

        else if (arg == "--max-quantity") {

            if (i + 1 >= argc) {
                throw std::runtime_error(
                    "--max-quantity requires a value"
                );
            }

            const auto value =
                std::stoull(argv[++i]);

            if (value == 0 ||
                value > UINT32_MAX)
            {
                throw std::runtime_error(
                    "invalid max quantity"
                );
            }

            config.max_quantity =
                static_cast<std::uint32_t>(value);

            has_max_quantity = true;
        }

        else if (arg == "--participation-cap") {

            if (i + 1 >= argc) {
                throw std::runtime_error(
                    "--participation-cap requires a value"
                );
            }

            config.participation_cap =
                std::stod(argv[++i]);

            if (config.participation_cap < 0.0 ||
                config.participation_cap > 1.0)
            {
                throw std::runtime_error(
                    "participation cap must be in [0, 1]"
                );
            }

            has_participation_cap = true;
        }

        else if (arg == "--vwap-window-ms") {

            if (i + 1 >= argc) {
                throw std::runtime_error(
                    "--vwap-window-ms requires a value"
                );
            }

            config.vwap_window_ms =
                std::stoull(argv[++i]);

            if (config.vwap_window_ms == 0) {
                throw std::runtime_error(
                    "VWAP window must be positive"
                );
            }

            has_vwap_window = true;
        }

        else if (arg == "--band-bps") {

            if (i + 1 >= argc) {
                throw std::runtime_error(
                    "--band-bps requires a value"
                );
            }

            config.band_bps =
                std::stod(argv[++i]);

            if (config.band_bps < 0.0) {
                throw std::runtime_error(
                    "band bps cannot be negative"
                );
            }

            has_band_bps = true;
        }

        else if (arg == "--md-host") {

            if (i + 1 >= argc) {
                throw std::runtime_error(
                    "--md-host requires a value"
                );
            }

            config.md_host = argv[++i];

            if (config.md_host.empty()) {
                throw std::runtime_error(
                    "MD host cannot be empty"
                );
            }

            has_md_host = true;
        }

        else if (arg == "--md-port") {

            if (i + 1 >= argc) {
                throw std::runtime_error(
                    "--md-port requires a value"
                );
            }

            const auto value =
                std::stoul(argv[++i]);

            if (value == 0 ||
                value > 65535)
            {
                throw std::runtime_error(
                    "invalid MD port"
                );
            }

            config.md_port =
                static_cast<std::uint16_t>(value);

            has_md_port = true;
        }

        else if (arg == "--oe-host") {

            if (i + 1 >= argc) {
                throw std::runtime_error(
                    "--oe-host requires a value"
                );
            }

            config.oe_host = argv[++i];

            if (config.oe_host.empty()) {
                throw std::runtime_error(
                    "OE host cannot be empty"
                );
            }

            has_oe_host = true;
        }

        else if (arg == "--oe-port") {

            if (i + 1 >= argc) {
                throw std::runtime_error(
                    "--oe-port requires a value"
                );
            }

            const auto value =
                std::stoul(argv[++i]);

            if (value == 0 ||
                value > 65535)
            {
                throw std::runtime_error(
                    "invalid OE port"
                );
            }

            config.oe_port =
                static_cast<std::uint16_t>(value);

            has_oe_port = true;
        }

        else if (arg == "--transport") {

            if (i + 1 >= argc) {
                throw std::runtime_error(
                    "--transport requires a value"
                );
            }

            config.transport = argv[++i];

            if (config.transport != "tcp") {
                throw std::runtime_error(
                    "only tcp transport is supported"
                );
            }

            has_transport = true;
        }

        else {
            throw std::runtime_error(
                "unknown argument: " + arg
            );
        }
    }

    if (!has_symbol)
        throw std::runtime_error("--symbol is required");

    if (!has_max_quantity)
        throw std::runtime_error("--max-quantity is required");

    if (!has_participation_cap)
        throw std::runtime_error("--participation-cap is required");

    if (!has_vwap_window)
        throw std::runtime_error("--vwap-window-ms is required");

    if (!has_band_bps)
        throw std::runtime_error("--band-bps is required");

    if (!has_md_host)
        throw std::runtime_error("--md-host is required");

    if (!has_md_port)
        throw std::runtime_error("--md-port is required");

    if (!has_oe_host)
        throw std::runtime_error("--oe-host is required");

    if (!has_oe_port)
        throw std::runtime_error("--oe-port is required");

    if (!has_transport)
        throw std::runtime_error("--transport is required");

    return config;
}