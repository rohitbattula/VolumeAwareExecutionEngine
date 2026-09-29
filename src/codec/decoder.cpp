//
// Created by rohit on 9/1/26.
//
#include "slipstream/codec/decoder.h"
#include "slipstream/codec/protocol.h"

#include <stdexcept>

namespace slipstream::codec
{

    std::uint8_t read_u8(std::span<const std::byte> buffer)
    {
        if (buffer.size() < 1) {
            throw std::runtime_error(
                "Buffer too small for uint8_t"
            );
        }

        return std::to_integer<std::uint8_t>(buffer[0]);
        }


    std::uint16_t read_u16(std::span<const std::byte> buffer) {
        if (buffer.size() < 2) {
            throw std::runtime_error(
                "Buffer too small for uint16_t"
            );
        }

        return
            (static_cast<std::uint16_t>(
                std::to_integer<std::uint8_t>(buffer[0]) << 8)
            |
            static_cast<std::uint16_t>(
                std::to_integer<std::uint8_t>(buffer[1])
            ));
    }


    std::uint32_t read_u32(std::span<const std::byte> buffer)
    {
        if (buffer.size() < 4) {
            throw std::runtime_error(
                "Buffer too small for uint32_t"
            );
        }

        return
            (static_cast<std::uint32_t>(
                std::to_integer<std::uint8_t>(buffer[0])
            ) << 24)
            |
            (static_cast<std::uint32_t>(
                std::to_integer<std::uint8_t>(buffer[1])
            ) << 16)
            |
            (static_cast<std::uint32_t>(
                std::to_integer<std::uint8_t>(buffer[2])
            ) << 8)
            |
            static_cast<std::uint32_t>(
                std::to_integer<std::uint8_t>(buffer[3])
            );
    }


    std::uint64_t read_u64(std::span<const std::byte> buffer)
    {
        if (buffer.size() < 8) {
            throw std::runtime_error(
                "Buffer too small for uint64_t"
            );
        }

        std::uint64_t value = 0;

        for (std::size_t i = 0; i < 8; ++i) {
            value <<= 8;

            value |= static_cast<std::uint64_t>(
                std::to_integer<std::uint8_t>(
                    buffer[i]
                )
            );
        }

        return value;
    }


    std::int64_t read_i64(std::span<const std::byte> buffer)
    {
        return static_cast<std::int64_t>(
            read_u64(buffer)
        );
    }

    std::string read_symbol(std::span<const std::byte> buffer)
    {
        if (buffer.size() < SYMBOL_SIZE) {
            throw std::runtime_error(
                "Buffer too small for symbol"
            );
        }

        std::string symbol;

        for (std::size_t i = 0; i < SYMBOL_SIZE; ++i) {

            const char c =
                static_cast<char>(
                    std::to_integer<unsigned char>(
                        buffer[i]
                    )
                );

            if (c == '\0') {
                break;
            }

            symbol.push_back(c);
        }

        return symbol;
    }

    Quote decode_quote(std::span<const std::byte> frame)
    {
        if (frame.size() < QUOTE_FRAME_SIZE) {
            throw std::runtime_error(
                "Incomplete Quote frame"
            );
        }

        std::size_t offset = 0;

        const auto body_len =
            read_u16(frame.subspan(offset));
        offset += 2;

        const auto msg_type =
            read_u8(frame.subspan(offset));
        offset += 1;

        const auto version =
            read_u8(frame.subspan(offset));
        offset += 1;

        if (body_len != QUOTE_BODY_SIZE) {
            throw std::runtime_error(
                "Invalid Quote body length"
            );
        }

        if (msg_type !=
            static_cast<std::uint8_t>(
                MessageType::Quote))
        {
            throw std::runtime_error(
                "Frame is not a Quote"
            );
        }

        if (version != PROTOCOL_VERSION) {
            throw std::runtime_error(
                "Unsupported protocol version"
            );
        }

        Quote quote{};

        quote.symbol = read_symbol(frame.subspan(offset));
        offset += SYMBOL_SIZE;

        quote.timestamp = std::chrono::nanoseconds{read_u64(frame.subspan(offset))};
        offset += 8;

        quote.bidQty = read_u32(frame.subspan(offset));
        offset += 4;

        quote.bidPrice = read_i64(frame.subspan(offset));
        offset += 8;

        quote.askQty = read_u32(frame.subspan(offset));
        offset += 4;

        quote.askPrice = read_i64(frame.subspan(offset));
        offset += 8;

        return quote;
    }

    Trade decode_trade(std::span<const std::byte> frame)
    {
        if (frame.size() < TRADE_FRAME_SIZE) {
            throw std::runtime_error(
                "Incomplete Trade frame"
            );
        }

        std::size_t offset = 0;

        const auto body_len = read_u16(frame.subspan(offset));
        offset += 2;

        const auto msg_type = read_u8(frame.subspan(offset));
        offset += 1;

        const auto version = read_u8(frame.subspan(offset));
        offset += 1;

        if (body_len != TRADE_BODY_SIZE) {
            throw std::runtime_error(
                "Invalid Trade body length"
            );
        }

        if (msg_type != static_cast<std::uint8_t>(MessageType::Trade))
        {
            throw std::runtime_error(
                "Frame is not a Trade"
            );
        }

        if (version != PROTOCOL_VERSION) {
            throw std::runtime_error(
                "Unsupported protocol version"
            );
        }

        Trade trade{};

        trade.symbol = read_symbol(frame.subspan(offset));
        offset += SYMBOL_SIZE;

        trade.timestamp =
            std::chrono::nanoseconds{read_u64(frame.subspan(offset))
        };
        offset += 8;

        trade.qty = read_u32(frame.subspan(offset));
        offset += 4;

        trade.price = read_i64(frame.subspan(offset));
        offset += 8;

        // The CSV-level Trade struct does not store these.
        trade.aggressor = static_cast<char>(
            read_u8(frame.subspan(offset))
        );
        offset += 1;

        if (trade.aggressor != 'B' && trade.aggressor != 'S' && trade.aggressor != '?')
        {
            throw std::runtime_error(
                "Invalid Trade aggressor"
            );
        }

        trade.id = read_i64(frame.subspan(offset));
        offset += 8;

        return trade;
    }

    NewOrder decode_new_order(std::span<const std::byte> frame)
    {
        if (frame.size() < NEW_ORDER_FRAME_SIZE) {
            throw std::runtime_error("Incomplete NewOrder frame");
        }

        std::size_t offset = 0;

        const auto body_len = read_u16(frame.subspan(offset));
        offset += 2;

        const auto msg_type = read_u8(frame.subspan(offset));
        offset += 1;

        const auto version = read_u8(frame.subspan(offset));
        offset += 1;

        if (body_len != NEW_ORDER_BODY_SIZE) {
            throw std::runtime_error("Invalid NewOrder body length");
        }

        if (msg_type != static_cast<std::uint8_t>(MessageType::NewOrder)) {
            throw std::runtime_error("Frame is not a NewOrder");
        }

        if (version != PROTOCOL_VERSION) {
            throw std::runtime_error("Unsupported protocol version");
        }

        NewOrder order{};

        order.client_order_id = read_u64(frame.subspan(offset));
        offset += 8;

        order.symbol = read_symbol(frame.subspan(offset));
        offset += SYMBOL_SIZE;

        order.status = static_cast<char>(read_u8(frame.subspan(offset)));
        offset += 1;

        if (order.status != 'A' && order.status != 'R') {
            throw std::runtime_error("Invalid NewOrder status");
        }

        order.timestamp = std::chrono::nanoseconds{
            read_u64(frame.subspan(offset))
        };
        offset += 8;

        order.trade_id = read_i64(frame.subspan(offset));
        offset += 8;

        order.side = static_cast<char>(read_u8(frame.subspan(offset)));
        offset += 1;

        if (order.side != 'B' && order.side != 'S' && order.side != '?') {
            throw std::runtime_error("Invalid NewOrder side");
        }

        order.qty = read_u32(frame.subspan(offset));
        offset += 4;

        order.limit_price = read_i64(frame.subspan(offset));
        offset += 8;

        return order;
    }

    Heartbeat decode_heartbeat(std::span<const std::byte> buffer)
    {
        if (buffer.size() < HEADER_SIZE + 8) {
            throw std::runtime_error("Invalid Heartbeat frame");
        }

        std::size_t offset = 0;

        const auto body_len = read_u16(buffer.subspan(offset));
        offset += 2;

        const auto msg_type =
            static_cast<MessageType>(
                std::to_integer<std::uint8_t>(buffer[offset++])
            );

        const auto version = std::to_integer<std::uint8_t>(buffer[offset++]);

        if (body_len != 8 ||
            msg_type != MessageType::Heartbeat ||
            version != PROTOCOL_VERSION) {
            throw std::runtime_error("Invalid Heartbeat");
            }

        const auto ts = read_u64(buffer.subspan(offset));

        return Heartbeat{
            .timestamp = std::chrono::nanoseconds{ts}
        };
    }

    SessionControl decode_session_control(std::span<const std::byte> buffer)
    {
        if (buffer.size() < HEADER_SIZE + 9) {
            throw std::runtime_error(
                "Invalid SessionControl frame"
            );
        }

        std::size_t offset = 0;

        const auto body_len = read_u16(buffer.subspan(offset));
        offset += 2;

        const auto msg_type =
            static_cast<MessageType>(
                std::to_integer<std::uint8_t>(buffer[offset++])
            );

        const auto version = std::to_integer<std::uint8_t>(buffer[offset++]);

        if (body_len != 9 ||
            msg_type != MessageType::SessionControl ||
            version != PROTOCOL_VERSION) {
            throw std::runtime_error("Invalid SessionControl");
            }

        const auto ts = read_u64(buffer.subspan(offset));
        offset += 8;

        const auto state_value = std::to_integer<std::uint8_t>(buffer[offset]);

        if (state_value > 2) {
            throw std::runtime_error(
                "Invalid SessionControl state"
            );
        }

        return SessionControl{
            .timestamp = std::chrono::nanoseconds{ts},
            .state = static_cast<SessionState>(state_value)
        };
    }


}
