#include <gtest/gtest.h>

#include "slipstream/rolling_vwap.h"

#include <chrono>
#include <stdexcept>


TEST(RollingVWAPTest, ComputesVWAPFromQuotes)
{
    RollingVWAP vwap{
        std::chrono::seconds{30}
    };


    Quote q1{
        .timestamp = std::chrono::seconds{1},
        .symbol = "SYNTH1",

        // $20.00
        .bidPrice = 200000,
        .bidQty = 200,

        // $21.00
        .askPrice = 210000,
        .askQty = 300
    };


    Quote q2{
        .timestamp = std::chrono::seconds{2},
        .symbol = "SYNTH1",

        // $22.00
        .bidPrice = 220000,
        .bidQty = 250,

        // $25.00
        .askPrice = 250000,
        .askQty = 400
    };


    vwap.add_quote(q1);
    vwap.add_quote(q2);


    EXPECT_EQ(vwap.size(), 2);

    // approximately $22.2231
    EXPECT_EQ(
        vwap.vwap(),
        222231
    );
}

TEST(RollingVWAPTest, EvictsQuotesOutsideWindow)
{
    RollingVWAP vwap{
        std::chrono::milliseconds{3000}
    };


    Quote q1{
        .timestamp = std::chrono::milliseconds{1000},
        .symbol = "SYNTH1",
        .bidPrice = 100000,
        .bidQty = 100,
        .askPrice = 100000,
        .askQty = 100
    };


    Quote q2{
        .timestamp = std::chrono::milliseconds{2000},
        .symbol = "SYNTH1",
        .bidPrice = 200000,
        .bidQty = 100,
        .askPrice = 200000,
        .askQty = 100
    };


    Quote q3{
        .timestamp = std::chrono::milliseconds{5001},
        .symbol = "SYNTH1",
        .bidPrice = 300000,
        .bidQty = 100,
        .askPrice = 300000,
        .askQty = 100
    };


    vwap.add_quote(q1);
    vwap.add_quote(q2);
    vwap.add_quote(q3);


    // At 5001 ms:
    //
    // cutoff = 2001 ms
    //
    // q1 @ 1000 -> removed
    // q2 @ 2000 -> removed
    // q3 @ 5001 -> remains

    EXPECT_EQ(vwap.size(), 1);

    EXPECT_EQ(
        vwap.vwap(),
        300000
    );
}

TEST(RollingVWAPTest, KeepsQuoteExactlyOnCutoff)
{
    RollingVWAP vwap{
        std::chrono::milliseconds{3000}
    };


    Quote q1{
        .timestamp = std::chrono::milliseconds{2000},
        .symbol = "SYNTH1",
        .bidPrice = 100000,
        .bidQty = 100,
        .askPrice = 100000,
        .askQty = 100
    };


    Quote q2{
        .timestamp = std::chrono::milliseconds{5000},
        .symbol = "SYNTH1",
        .bidPrice = 200000,
        .bidQty = 100,
        .askPrice = 200000,
        .askQty = 100
    };


    vwap.add_quote(q1);
    vwap.add_quote(q2);


    // cutoff = exactly 2000 ms.
    //
    // Our window is inclusive at the boundary.

    EXPECT_EQ(vwap.size(), 2);

    EXPECT_EQ(
        vwap.vwap(),
        150000
    );
}

TEST(RollingVWAPTest, ThrowsWhenEmpty)
{
    RollingVWAP vwap{
        std::chrono::seconds{30}
    };

    EXPECT_TRUE(vwap.empty());

    EXPECT_THROW(
        vwap.vwap(),
        std::runtime_error
    );
}