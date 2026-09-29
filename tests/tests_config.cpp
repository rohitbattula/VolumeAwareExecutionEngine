#include <gtest/gtest.h>

#include "slipstream/config.h"

TEST(ConfigTest, ParsesAllArguments)
{
    const char* args[] = {
        "slipstream",
        "--symbol", "SYNTH1",
        "--max-quantity", "500",
        "--participation-cap", "0.15",
        "--vwap-window-ms", "30000",
        "--band-bps", "25.5",
        "--md-host", "127.0.0.1",
        "--md-port", "14200",
        "--oe-host", "127.0.0.1",
        "--oe-port", "14300",
        "--transport", "tcp"
    };

    constexpr int argc = std::size(args);

    auto config =
        parse_config(
            argc,
            const_cast<char**>(args)
        );

    EXPECT_EQ(config.symbol, "SYNTH1");
    EXPECT_EQ(config.max_quantity, 500);

    EXPECT_DOUBLE_EQ(
        config.participation_cap,
        0.15
    );

    EXPECT_EQ(
        config.vwap_window_ms,
        30000
    );

    EXPECT_DOUBLE_EQ(
        config.band_bps,
        25.5
    );

    EXPECT_EQ(
        config.md_host,
        "127.0.0.1"
    );

    EXPECT_EQ(
        config.md_port,
        14200
    );

    EXPECT_EQ(
        config.oe_host,
        "127.0.0.1"
    );

    EXPECT_EQ(
        config.oe_port,
        14300
    );

    EXPECT_EQ(
        config.transport,
        "tcp"
    );
}

TEST(ConfigTest, RejectsParticipationCapAboveOne)
{
    const char* args[] = {
        "slipstream",
        "--symbol", "SYNTH1",
        "--max-quantity", "500",
        "--participation-cap", "1.5",
        "--vwap-window-ms", "30000",
        "--band-bps", "25.5",
        "--md-host", "127.0.0.1",
        "--md-port", "14200",
        "--oe-host", "127.0.0.1",
        "--oe-port", "14300",
        "--transport", "tcp"
    };

    constexpr int argc = std::size(args);

    EXPECT_THROW(
        parse_config(
            argc,
            const_cast<char**>(args)
        ),
        std::runtime_error
    );
}

TEST(ConfigTest, RejectsUnsupportedTransport)
{
    const char* args[] = {
        "slipstream",
        "--symbol", "SYNTH1",
        "--max-quantity", "500",
        "--participation-cap", "0.15",
        "--vwap-window-ms", "30000",
        "--band-bps", "25.5",
        "--md-host", "127.0.0.1",
        "--md-port", "14200",
        "--oe-host", "127.0.0.1",
        "--oe-port", "14300",
        "--transport", "udp"
    };

    constexpr int argc = std::size(args);

    EXPECT_THROW(
        parse_config(
            argc,
            const_cast<char**>(args)
        ),
        std::runtime_error
    );
}
