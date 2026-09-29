//
// Created by rohit on 9/1/26.
//
#include <gtest/gtest.h>

#include "slipstream/timestamp.h"

#include <chrono>

TEST(TimestampTest, ParsesMidnight)
{
    const auto ts = parseTimestamp("00:00:00.000");

    EXPECT_EQ(
        ts,
        std::chrono::nanoseconds{0}
    );
}

TEST(TimestampTest, ParsesMarketOpenStyleTimestamp)
{
    const auto ts = parseTimestamp("09:30:00.003");

    const auto expected =
        std::chrono::hours{9}
    + std::chrono::minutes{30}
    + std::chrono::milliseconds{3};

    EXPECT_EQ(
        ts,
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            expected
        )
    );
}

TEST(TimestampTest, ParsesEndOfDay)
{
    const auto ts = parseTimestamp("23:59:59.999");

    const auto expected =
        std::chrono::hours{23}
    + std::chrono::minutes{59}
    + std::chrono::seconds{59}
    + std::chrono::milliseconds{999};

    EXPECT_EQ(
        ts,
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            expected
        )
    );
}
