//
// Created by rohit on 9/1/26.
//
#include <gtest/gtest.h>

#include "slipstream/codec/encoder.h"
#include "slipstream/codec/decoder.h"
#include "slipstream/codec/stream_decoder.h"
#include "slipstream/market_types.h"

#include <array>
#include <cstddef>
#include <span>

TEST(StreamDecoderTest, HandlesQuoteSplitAcrossChunks)
{
    Quote quote{
        .timestamp = std::chrono::nanoseconds{123456789},
        .symbol = "SYNTH3",
        .bidPrice = 873700,
        .bidQty = 55,
        .askPrice = 874900,
        .askQty = 50
    };

    std::array<std::byte, 128> buffer{};

    const std::size_t bytes_written =
        slipstream::codec::encode_quote(
            quote,
            buffer
        );

    ASSERT_EQ(bytes_written, 48);

    slipstream::codec::StreamDecoder decoder;

    decoder.push(
        std::span<const std::byte>{
            buffer.data(),
            10
        }
    );

    EXPECT_FALSE(decoder.has_frame());

    decoder.push(
        std::span<const std::byte>{
            buffer.data() + 10,
            15
        }
    );

    EXPECT_FALSE(decoder.has_frame());

    decoder.push(
        std::span<const std::byte>{
            buffer.data() + 25,
            bytes_written - 25
        }
    );

    EXPECT_TRUE(decoder.has_frame());

    auto frame = decoder.pop_frame();

    EXPECT_EQ(frame.size(), 48);
    EXPECT_FALSE(decoder.has_frame());
}

TEST(StreamDecoderTest, HandlesQuoteOneByteAtATime)
{
    Quote quote{
        .timestamp = std::chrono::nanoseconds{123456789},
        .symbol = "SYNTH3",
        .bidPrice = 873700,
        .bidQty = 55,
        .askPrice = 874900,
        .askQty = 50
    };

    std::array<std::byte, 128> buffer{};

    const std::size_t bytes_written =
        slipstream::codec::encode_quote(quote, buffer);

    slipstream::codec::StreamDecoder decoder;

    for (std::size_t i = 0; i < bytes_written; ++i) {
        decoder.push(
            std::span<const std::byte>{
                buffer.data() + i,
                1
            }
        );

        if (i + 1 < bytes_written) {
            EXPECT_FALSE(decoder.has_frame());
        }
    }

    EXPECT_TRUE(decoder.has_frame());

    auto frame = decoder.pop_frame();

    EXPECT_EQ(frame.size(), bytes_written);
}

TEST(StreamDecoderTest, HandlesTwoFramesInOneChunk)
{
    Quote quote1{
        .timestamp = std::chrono::nanoseconds{100},
        .symbol = "SYNTH1",
        .bidPrice = 1000000,
        .bidQty = 10,
        .askPrice = 1010000,
        .askQty = 20
    };

    Quote quote2{
        .timestamp = std::chrono::nanoseconds{200},
        .symbol = "SYNTH2",
        .bidPrice = 2000000,
        .bidQty = 30,
        .askPrice = 2010000,
        .askQty = 40
    };

    std::array<std::byte, 128> buffer1{};
    std::array<std::byte, 128> buffer2{};

    const auto size1 =
        slipstream::codec::encode_quote(quote1, buffer1);

    const auto size2 =
        slipstream::codec::encode_quote(quote2, buffer2);

    std::vector<std::byte> combined;

    combined.insert(
        combined.end(),
        buffer1.begin(),
        buffer1.begin() + size1
    );

    combined.insert(
        combined.end(),
        buffer2.begin(),
        buffer2.begin() + size2
    );

    slipstream::codec::StreamDecoder decoder;

    decoder.push(combined);

    EXPECT_TRUE(decoder.has_frame());

    auto frame1 = decoder.pop_frame();

    EXPECT_EQ(frame1.size(), size1);

    EXPECT_TRUE(decoder.has_frame());

    auto frame2 = decoder.pop_frame();

    EXPECT_EQ(frame2.size(), size2);

    EXPECT_FALSE(decoder.has_frame());
}

TEST(StreamDecoderTest, HandlesOneAndHalfFrames)
{
    Quote quote1{
        .timestamp = std::chrono::nanoseconds{100},
        .symbol = "SYNTH1",
        .bidPrice = 1000000,
        .bidQty = 10,
        .askPrice = 1010000,
        .askQty = 20
    };

    Quote quote2{
        .timestamp = std::chrono::nanoseconds{200},
        .symbol = "SYNTH2",
        .bidPrice = 2000000,
        .bidQty = 30,
        .askPrice = 2010000,
        .askQty = 40
    };

    std::array<std::byte, 128> buffer1{};
    std::array<std::byte, 128> buffer2{};

    const auto size1 =
        slipstream::codec::encode_quote(quote1, buffer1);

    const auto size2 =
        slipstream::codec::encode_quote(quote2, buffer2);

    const std::size_t half_second = size2 / 2;

    std::vector<std::byte> first_chunk;

    first_chunk.insert(
        first_chunk.end(),
        buffer1.begin(),
        buffer1.begin() + size1
    );

    first_chunk.insert(
        first_chunk.end(),
        buffer2.begin(),
        buffer2.begin() + half_second
    );

    slipstream::codec::StreamDecoder decoder;

    decoder.push(first_chunk);

    EXPECT_TRUE(decoder.has_frame());

    auto frame1 = decoder.pop_frame();

    EXPECT_EQ(frame1.size(), size1);

    EXPECT_FALSE(decoder.has_frame());

    decoder.push(
        std::span<const std::byte>{
            buffer2.data() + half_second,
            size2 - half_second
        }
    );

    EXPECT_TRUE(decoder.has_frame());

    auto frame2 = decoder.pop_frame();

    EXPECT_EQ(frame2.size(), size2);

    EXPECT_FALSE(decoder.has_frame());
}



TEST(StreamDecoderTest, HandlesTradeSplitAcrossChunks)
{
    Trade trade{
        .timestamp = std::chrono::nanoseconds{987654321},
        .symbol = "SYNTH2",
        .price = 2485300,
        .qty = 65,
        .aggressor = '?',
        .id = 1
    };

    std::array<std::byte, 128> buffer{};

    const auto bytes_written =
        slipstream::codec::encode_trade(
            trade,
            buffer
        );

    ASSERT_EQ(bytes_written, 45);

    slipstream::codec::StreamDecoder decoder;

    // Simulate arbitrary recv() boundaries.
    decoder.push(
        std::span<const std::byte>{
            buffer.data(),
            3
        }
    );

    EXPECT_FALSE(decoder.has_frame());

    decoder.push(
        std::span<const std::byte>{
            buffer.data() + 3,
            12
        }
    );

    EXPECT_FALSE(decoder.has_frame());

    decoder.push(
        std::span<const std::byte>{
            buffer.data() + 15,
            bytes_written - 15
        }
    );

    EXPECT_TRUE(decoder.has_frame());

    auto frame = decoder.pop_frame();

    EXPECT_EQ(frame.size(), bytes_written);

    auto decoded =
        slipstream::codec::decode_trade(frame);

    EXPECT_EQ(decoded.timestamp, trade.timestamp);
    EXPECT_EQ(decoded.symbol, trade.symbol);
    EXPECT_EQ(decoded.price, trade.price);
    EXPECT_EQ(decoded.qty, trade.qty);
    EXPECT_EQ(decoded.aggressor, trade.aggressor);
    EXPECT_EQ(decoded.id, trade.id);

    EXPECT_FALSE(decoder.has_frame());
}

