#include <gtest/gtest.h>

#include "slipstream/l1_book.h"

#include <chrono>
#include <stdexcept>


TEST(L1BookTest, StartsUninitialized)
{
    L1Book book;

    EXPECT_FALSE(book.initialized());
}


TEST(L1BookTest, StoresLatestQuote)
{
    L1Book book;

    Quote quote{
        .timestamp = std::chrono::nanoseconds{100},
        .symbol = "SYNTH3",
        .bidPrice = 873700,
        .bidQty = 55,
        .askPrice = 874900,
        .askQty = 50
    };

    book.update(quote);

    EXPECT_TRUE(book.initialized());

    EXPECT_EQ(book.bid_price(), 873700);
    EXPECT_EQ(book.bid_qty(), 55);

    EXPECT_EQ(book.ask_price(), 874900);
    EXPECT_EQ(book.ask_qty(), 50);

    EXPECT_EQ(
        book.timestamp(),
        std::chrono::nanoseconds{100}
    );
}


TEST(L1BookTest, ReplacesPreviousQuote)
{
    L1Book book;

    Quote first{
        .timestamp = std::chrono::nanoseconds{100},
        .symbol = "SYNTH3",
        .bidPrice = 100000,
        .bidQty = 10,
        .askPrice = 101000,
        .askQty = 20
    };

    Quote second{
        .timestamp = std::chrono::nanoseconds{200},
        .symbol = "SYNTH3",
        .bidPrice = 110000,
        .bidQty = 30,
        .askPrice = 111000,
        .askQty = 40
    };

    book.update(first);
    book.update(second);

    EXPECT_EQ(book.bid_price(), 110000);
    EXPECT_EQ(book.bid_qty(), 30);

    EXPECT_EQ(book.ask_price(), 111000);
    EXPECT_EQ(book.ask_qty(), 40);

    EXPECT_EQ(
        book.timestamp(),
        std::chrono::nanoseconds{200}
    );
}


TEST(L1BookTest, ThrowsIfReadBeforeInitialization)
{
    L1Book book;

    EXPECT_THROW(
        book.bid_price(),
        std::runtime_error
    );

    EXPECT_THROW(
        book.bid_qty(),
        std::runtime_error
    );

    EXPECT_THROW(
        book.ask_price(),
        std::runtime_error
    );

    EXPECT_THROW(
        book.ask_qty(),
        std::runtime_error
    );

    EXPECT_THROW(
        book.timestamp(),
        std::runtime_error
    );
}
