#include "slipstream/config.h"
#include "slipstream/decision_engine.h"
#include "slipstream/l1_book.h"
#include "slipstream/market_types.h"

#include <gtest/gtest.h>

#include <chrono>

static Config make_config()
{
    Config config{};

    config.symbol = "SYNTH1";
    config.max_quantity = 500;
    config.participation_cap = 0.15;
    config.vwap_window_ms = 1000;
    config.band_bps = 25.0;

    return config;
}

static Quote make_quote(std::int64_t ts_ns,
                        std::int64_t bid,
                        std::int64_t ask)
{
    Quote quote{};

    quote.timestamp = std::chrono::nanoseconds{ts_ns};
    quote.symbol = "SYNTH1";
    quote.bidPrice = bid;
    quote.bidQty = 100;
    quote.askPrice = ask;
    quote.askQty = 100;

    return quote;
}

TEST(DecisionEngineTest, RejectsDuringWarmup)
{
    Config config = make_config();
    DecisionEngine engine{config};
    L1Book book;

    for (int i = 0; i < 5; ++i) {
        Quote quote = make_quote(
            i * 100'000'000LL,
            1'010'000,
            1'011'000
        );

        book.update(quote);
        engine.on_quote(quote);
    }

    Trade trade{};
    trade.timestamp = std::chrono::nanoseconds{2'000'000'000LL};
    trade.symbol = "SYNTH1";
    trade.price = 1'011'000;
    trade.qty = 100;

    const auto result =
        engine.evaluate(trade, book, 1'020'000);

    EXPECT_FALSE(result.accepted);
    EXPECT_STREQ(result.reason, "WARMUP");
}

TEST(DecisionEngineTest, AcceptsValidBuy)
{
    Config config = make_config();
    DecisionEngine engine{config};
    L1Book book;

    for (int i = 0; i < 10; ++i) {
        Quote quote = make_quote(
            i * 100'000'000LL,
            990'000,
            995'000
        );

        book.update(quote);
        engine.on_quote(quote);
    }

    // Push us beyond the 1 second warm-up window.
    Quote final_quote = make_quote(
        1'100'000'000LL,
        990'000,
        995'000
    );

    book.update(final_quote);
    engine.on_quote(final_quote);

    Trade trade{};
    trade.timestamp = std::chrono::nanoseconds{1'200'000'000LL};
    trade.symbol = "SYNTH1";
    trade.price = 995'000;
    trade.qty = 100;

    const std::int64_t vwap = 1'000'000;

    const auto result =
        engine.evaluate(trade, book, vwap);

    EXPECT_TRUE(result.accepted);
    EXPECT_EQ(result.side, 'B');
    EXPECT_STREQ(result.reason, "ACCEPTED");
}

TEST(DecisionEngineTest, AcceptsValidSell)
{
    Config config = make_config();
    DecisionEngine engine{config};
    L1Book book;

    for (int i = 0; i < 10; ++i) {
        Quote quote = make_quote(
            i * 100'000'000LL,
            1'005'000,
            1'010'000
        );

        book.update(quote);
        engine.on_quote(quote);
    }

    Quote final_quote = make_quote(
        1'100'000'000LL,
        1'005'000,
        1'010'000
    );

    book.update(final_quote);
    engine.on_quote(final_quote);

    Trade trade{};
    trade.timestamp = std::chrono::nanoseconds{1'200'000'000LL};
    trade.symbol = "SYNTH1";
    trade.price = 1'005'000;
    trade.qty = 100;

    const std::int64_t vwap = 1'000'000;

    const auto result =
        engine.evaluate(trade, book, vwap);

    EXPECT_TRUE(result.accepted);
    EXPECT_EQ(result.side, 'S');
    EXPECT_STREQ(result.reason, "ACCEPTED");
}

TEST(DecisionEngineTest, RejectsAboveMaxQuantity)
{
    Config config = make_config();
    DecisionEngine engine{config};
    L1Book book;

    for (int i = 0; i < 10; ++i) {
        Quote quote = make_quote(
            i * 100'000'000LL,
            990'000,
            995'000
        );

        book.update(quote);
        engine.on_quote(quote);
    }

    Quote final_quote = make_quote(
        1'100'000'000LL,
        990'000,
        995'000
    );

    book.update(final_quote);
    engine.on_quote(final_quote);

    Trade trade{};
    trade.timestamp = std::chrono::nanoseconds{1'200'000'000LL};
    trade.symbol = "SYNTH1";
    trade.price = 995'000;

    // Config says max_quantity = 500.
    trade.qty = 501;

    const auto result =
        engine.evaluate(trade, book, 1'000'000);

    EXPECT_FALSE(result.accepted);
    EXPECT_STREQ(result.reason, "MAX_QUANTITY");
}

TEST(DecisionEngineTest, RejectsWhenParticipationCapExceeded)
{
    Config config = make_config();

    config.max_quantity = 500;
    config.participation_cap = 0.15;

    DecisionEngine engine{config};
    L1Book book;

    for (int i = 0; i < 10; ++i) {
        Quote quote = make_quote(
            i * 100'000'000LL,
            990'000,
            995'000
        );

        quote.bidQty = 50;
        quote.askQty = 50;

        book.update(quote);
        engine.on_quote(quote);
    }

    Quote final_quote = make_quote(
        1'100'000'000LL,
        990'000,
        995'000
    );

    final_quote.bidQty = 50;
    final_quote.askQty = 50;

    book.update(final_quote);
    engine.on_quote(final_quote);

    // 11 quotes * 100 volume = 1100 market qty.
    // 15% = maximum 165 qty.

    Trade first{};
    first.timestamp = std::chrono::nanoseconds{1'200'000'000LL};
    first.symbol = "SYNTH1";
    first.price = 995'000;
    first.qty = 100;

    auto first_result =
        engine.evaluate(first, book, 1'000'000);

    EXPECT_TRUE(first_result.accepted);

    Trade second = first;
    second.timestamp = std::chrono::nanoseconds{1'300'000'000LL};
    second.qty = 100;

    auto second_result =
        engine.evaluate(second, book, 1'000'000);

    EXPECT_FALSE(second_result.accepted);
    EXPECT_STREQ(second_result.reason, "PARTICIPATION");
}