//
// Created by rohit on 9/1/26.
//
#include <gtest/gtest.h>

#include "slipstream/codec/encoder.h"
#include "slipstream/codec/decoder.h"
#include "slipstream/codec/protocol.h"
#include "slipstream/market_types.h"

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>



TEST(CodecRoundTripTest, QuoteEncodeDecode)
{
    Quote original{
        .timestamp = std::chrono::nanoseconds{123456789},
        .symbol = "SYNTH3",
        .bidPrice = 873700,
        .bidQty = 55,
        .askPrice = 874900,
        .askQty = 50
    };

    std::array<std::byte, 128> buffer{};

    const auto bytes_written =
        slipstream::codec::encode_quote(
            original,
            buffer
        );

    ASSERT_EQ(
        bytes_written,
        slipstream::codec::QUOTE_FRAME_SIZE
    );

    const auto decoded =
        slipstream::codec::decode_quote(
            std::span<const std::byte>{
                buffer.data(),
                bytes_written
            }
        );

    EXPECT_EQ(decoded.timestamp, original.timestamp);
    EXPECT_EQ(decoded.symbol, original.symbol);

    EXPECT_EQ(decoded.bidPrice, original.bidPrice);
    EXPECT_EQ(decoded.bidQty, original.bidQty);

    EXPECT_EQ(decoded.askPrice, original.askPrice);
    EXPECT_EQ(decoded.askQty, original.askQty);
}



TEST(CodecRoundTripTest, TradeEncodeDecode)
{
    Trade original{
        .timestamp = std::chrono::nanoseconds{987654321},
        .symbol = "SYNTH2",
        .price = 2485300,
        .qty = 65,
        .aggressor = '?',
        .id = 42
    };

    std::array<std::byte, 128> buffer{};

    const auto bytes_written =
        slipstream::codec::encode_trade(
            original,
            buffer
        );

    ASSERT_EQ(
        bytes_written,
        slipstream::codec::TRADE_FRAME_SIZE
    );

    const auto decoded =
        slipstream::codec::decode_trade(
            std::span<const std::byte>{
                buffer.data(),
                bytes_written
            }
        );

    EXPECT_EQ(decoded.timestamp, original.timestamp);
    EXPECT_EQ(decoded.symbol, original.symbol);

    EXPECT_EQ(decoded.price, original.price);
    EXPECT_EQ(decoded.qty, original.qty);

    EXPECT_EQ(decoded.aggressor, original.aggressor);
    EXPECT_EQ(decoded.id, original.id);
}



TEST(CodecErrorTest, RejectsTooSmallQuoteFrame)
{
    std::array<std::byte, 10> buffer{};

    EXPECT_THROW(
        slipstream::codec::decode_quote(buffer),
        std::runtime_error
    );
}


TEST(CodecErrorTest, RejectsTooSmallTradeFrame)
{
    std::array<std::byte, 10> buffer{};

    EXPECT_THROW(
        slipstream::codec::decode_trade(buffer),
        std::runtime_error
    );
}



TEST(CodecErrorTest, RejectsWrongQuoteMessageType)
{
    Quote quote{
        .timestamp = std::chrono::nanoseconds{123},
        .symbol = "SYNTH1",
        .bidPrice = 1000000,
        .bidQty = 10,
        .askPrice = 1010000,
        .askQty = 20
    };

    std::array<std::byte, 128> buffer{};

    const auto size =
        slipstream::codec::encode_quote(
            quote,
            buffer
        );


    buffer[2] =
        static_cast<std::byte>(
            static_cast<std::uint8_t>(
                slipstream::codec::MessageType::Trade
            )
        );

    EXPECT_THROW(
        slipstream::codec::decode_quote(
            std::span<const std::byte>{
                buffer.data(),
                size
            }
        ),
        std::runtime_error
    );
}


TEST(CodecErrorTest, RejectsWrongTradeMessageType)
{
    Trade trade{
        .timestamp = std::chrono::nanoseconds{123},
        .symbol = "SYNTH2",
        .price = 2485300,
        .qty = 65,
        .aggressor = '?',
        .id = 1
    };

    std::array<std::byte, 128> buffer{};

    const auto size =
        slipstream::codec::encode_trade(
            trade,
            buffer
        );

    buffer[2] =
        static_cast<std::byte>(
            static_cast<std::uint8_t>(
                slipstream::codec::MessageType::Quote
            )
        );

    EXPECT_THROW(
        slipstream::codec::decode_trade(
            std::span<const std::byte>{
                buffer.data(),
                size
            }
        ),
        std::runtime_error
    );
}


TEST(CodecErrorTest, RejectsWrongQuoteProtocolVersion)
{
    Quote quote{
        .timestamp = std::chrono::nanoseconds{123},
        .symbol = "SYNTH1",
        .bidPrice = 1000000,
        .bidQty = 10,
        .askPrice = 1010000,
        .askQty = 20
    };

    std::array<std::byte, 128> buffer{};

    const auto size =
        slipstream::codec::encode_quote(
            quote,
            buffer
        );

    // byte 3 = protocol version
    buffer[3] = std::byte{99};

    EXPECT_THROW(
        slipstream::codec::decode_quote(
            std::span<const std::byte>{
                buffer.data(),
                size
            }
        ),
        std::runtime_error
    );
}



TEST(CodecErrorTest, RejectsWrongTradeProtocolVersion)
{
    Trade trade{
        .timestamp = std::chrono::nanoseconds{123},
        .symbol = "SYNTH2",
        .price = 2485300,
        .qty = 65,
        .aggressor = '?',
        .id = 1
    };

    std::array<std::byte, 128> buffer{};

    const auto size =
        slipstream::codec::encode_trade(
            trade,
            buffer
        );

    buffer[3] = std::byte{99};

    EXPECT_THROW(
        slipstream::codec::decode_trade(
            std::span<const std::byte>{
                buffer.data(),
                size
            }
        ),
        std::runtime_error
    );
}



TEST(CodecErrorTest, RejectsWrongQuoteBodyLength)
{
    Quote quote{
        .timestamp = std::chrono::nanoseconds{123},
        .symbol = "SYNTH1",
        .bidPrice = 1000000,
        .bidQty = 10,
        .askPrice = 1010000,
        .askQty = 20
    };

    std::array<std::byte, 128> buffer{};

    const auto size =
        slipstream::codec::encode_quote(
            quote,
            buffer
        );


    buffer[0] = std::byte{0x00};
    buffer[1] = std::byte{0x2B};

    EXPECT_THROW(
        slipstream::codec::decode_quote(
            std::span<const std::byte>{
                buffer.data(),
                size
            }
        ),
        std::runtime_error
    );
}




TEST(CodecErrorTest, RejectsWrongTradeBodyLength)
{
    Trade trade{
        .timestamp = std::chrono::nanoseconds{123},
        .symbol = "SYNTH2",
        .price = 2485300,
        .qty = 65,
        .aggressor = '?',
        .id = 1
    };

    std::array<std::byte, 128> buffer{};

    const auto size =
        slipstream::codec::encode_trade(
            trade,
            buffer
        );

    buffer[0] = std::byte{0x00};
    buffer[1] = std::byte{0x28};

    EXPECT_THROW(
        slipstream::codec::decode_trade(
            std::span<const std::byte>{
                buffer.data(),
                size
            }
        ),
        std::runtime_error
    );
}




TEST(CodecErrorTest, RejectsInvalidTradeAggressor)
{
    Trade trade{
        .timestamp = std::chrono::nanoseconds{123},
        .symbol = "SYNTH2",
        .price = 2485300,
        .qty = 65,
        .aggressor = '?',
        .id = 1
    };

    std::array<std::byte, 128> buffer{};

    const auto size =
        slipstream::codec::encode_trade(
            trade,
            buffer
        );


    buffer[36] = std::byte{'X'};

    EXPECT_THROW(
        slipstream::codec::decode_trade(
            std::span<const std::byte>{
                buffer.data(),
                size
            }
        ),
        std::runtime_error
    );
}

TEST(NewOrderCodec, RoundTrip)
{
    NewOrder input{
        .client_order_id = 1,
        .symbol = "SYNTH1",
        .status = 'A',
        .timestamp = std::chrono::nanoseconds{123456789},
        .trade_id = 42,
        .side = 'B',
        .qty = 100,
        .limit_price = 1012500
    };

    std::array<std::byte, 128> buffer{};

    const std::size_t bytes_written =
        slipstream::codec::encode_new_order(input, buffer);

    const NewOrder output =
        slipstream::codec::decode_new_order(
            std::span<const std::byte>{buffer.data(), bytes_written}
        );

    EXPECT_EQ(output.client_order_id, input.client_order_id);
    EXPECT_EQ(output.symbol, input.symbol);
    EXPECT_EQ(output.status, input.status);
    EXPECT_EQ(output.timestamp, input.timestamp);
    EXPECT_EQ(output.trade_id, input.trade_id);
    EXPECT_EQ(output.side, input.side);
    EXPECT_EQ(output.qty, input.qty);
    EXPECT_EQ(output.limit_price, input.limit_price);
}

TEST(NewOrderCodec, RejectsInvalidStatus)
{
    NewOrder order{
        .client_order_id = 1,
        .symbol = "SYNTH1",
        .status = 'X',
        .timestamp = std::chrono::nanoseconds{100},
        .trade_id = 1,
        .side = 'B',
        .qty = 10,
        .limit_price = 1000000
    };

    std::array<std::byte, 128> buffer{};

    EXPECT_THROW(
        slipstream::codec::encode_new_order(order, buffer),
        std::runtime_error
    );
}

TEST(NewOrderCodec, RejectsInvalidSide)
{
    NewOrder order{
        .client_order_id = 1,
        .symbol = "SYNTH1",
        .status = 'A',
        .timestamp = std::chrono::nanoseconds{100},
        .trade_id = 1,
        .side = 'X',
        .qty = 10,
        .limit_price = 1000000
    };

    std::array<std::byte, 128> buffer{};

    EXPECT_THROW(
        slipstream::codec::encode_new_order(order, buffer),
        std::runtime_error
    );
}

TEST(NewOrderCodecTest, AllowsUnknownSideQuestionMark)
{
    NewOrder order{};
    order.client_order_id = 1;
    order.symbol = "SYNTH1";
    order.status = 'R';
    order.timestamp = std::chrono::nanoseconds{123};
    order.trade_id = 42;
    order.side = '?';
    order.qty = 100;
    order.limit_price = 1012300;

    std::array<std::byte, 128> buffer{};
    const std::size_t written =
        slipstream::codec::encode_new_order(order, buffer);

    auto decoded =
        slipstream::codec::decode_new_order(
            std::span<const std::byte>{buffer.data(), written}
        );

    EXPECT_EQ(decoded.side, '?');
    EXPECT_EQ(decoded.status, 'R');
    EXPECT_EQ(decoded.trade_id, 42);
}

TEST(CodecTest, HeartbeatRoundTrip)
{
    Heartbeat heartbeat{
        .timestamp = std::chrono::nanoseconds{123456789}
    };

    std::array<std::byte, 64> buffer{};

    const auto written =
            slipstream::codec::encode_heartbeat(heartbeat, buffer);

    const auto decoded =
            slipstream::codec::decode_heartbeat(
            std::span<const std::byte>{
                buffer.data(),
                written
            }
        );

    EXPECT_EQ(decoded.timestamp, heartbeat.timestamp);
}

TEST(CodecTest, SessionControlRoundTrip)
{
    SessionControl session{
        .timestamp = std::chrono::nanoseconds{987654321},
        .state = SessionState::Halt
    };

    std::array<std::byte, 64> buffer{};

    const auto written =
            slipstream::codec::encode_session_control(session, buffer);

    const auto decoded =
            slipstream::codec::decode_session_control(
            std::span<const std::byte>{
                buffer.data(),
                written
            }
        );

    EXPECT_EQ(decoded.timestamp, session.timestamp);
    EXPECT_EQ(decoded.state, SessionState::Halt);
}