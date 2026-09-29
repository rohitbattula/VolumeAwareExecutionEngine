#include "slipstream/codec/encoder.h"
#include "slipstream/codec/protocol.h"

#include <stdexcept>

namespace slipstream::codec
{

    std::size_t write_u8(std::span<std::byte> buffer, std::uint8_t value)
    {
        if (buffer.size() < 1) {
            throw std::runtime_error("Buffer too small for uint8_t");
        }

        buffer[0] = static_cast<std::byte>(value);

        return 1;
    }


    std::size_t write_u16(std::span<std::byte> buffer, std::uint16_t value)
    {
        if (buffer.size() < 2) {
            throw std::runtime_error("Buffer too small for uint16_t");
        }

        buffer[0] =
            static_cast<std::byte>((value >> 8) & 0xFF);

        buffer[1] =
            static_cast<std::byte>(value & 0xFF);

        return 2;
    }


    std::size_t write_u32(std::span<std::byte> buffer, std::uint32_t value)
    {
        if (buffer.size() < 4) {
            throw std::runtime_error("Buffer too small for uint32_t");
        }

        buffer[0] =
            static_cast<std::byte>((value >> 24) & 0xFF);

        buffer[1] =
            static_cast<std::byte>((value >> 16) & 0xFF);

        buffer[2] =
            static_cast<std::byte>((value >> 8) & 0xFF);

        buffer[3] =
            static_cast<std::byte>(value & 0xFF);

        return 4;
    }


    std::size_t write_u64(std::span<std::byte> buffer, std::uint64_t value)
    {
        if (buffer.size() < 8) {
            throw std::runtime_error("Buffer too small for uint64_t");
        }

        buffer[0] =
            static_cast<std::byte>((value >> 56) & 0xFF);

        buffer[1] =
            static_cast<std::byte>((value >> 48) & 0xFF);

        buffer[2] =
            static_cast<std::byte>((value >> 40) & 0xFF);

        buffer[3] =
            static_cast<std::byte>((value >> 32) & 0xFF);

        buffer[4] =
            static_cast<std::byte>((value >> 24) & 0xFF);

        buffer[5] =
            static_cast<std::byte>((value >> 16) & 0xFF);

        buffer[6] =
            static_cast<std::byte>((value >> 8) & 0xFF);

        buffer[7] =
            static_cast<std::byte>(value & 0xFF);

        return 8;
    }


    std::size_t write_i64(std::span<std::byte> buffer, std::int64_t value)
    {
        return write_u64(
            buffer,
            static_cast<std::uint64_t>(value)
        );
    }


    std::size_t write_symbol(std::span<std::byte> buffer, std::string_view symbol)
    {
        if (buffer.size() < SYMBOL_SIZE) {
            throw std::runtime_error(
                "Buffer too small for symbol"
            );
        }

        if (symbol.size() > SYMBOL_SIZE) {
            throw std::runtime_error(
                "Symbol exceeds protocol symbol size"
            );
        }

        // First zero out all 12 bytes.
        for (std::size_t i = 0; i < SYMBOL_SIZE; ++i) {
            buffer[i] = std::byte{0};
        }

        // Then copy the actual symbol.
        for (std::size_t i = 0; i < symbol.size(); ++i) {
            buffer[i] =
                static_cast<std::byte>(
                    static_cast<unsigned char>(symbol[i])
                );
        }

        return SYMBOL_SIZE;
    }

    std::size_t encode_quote(const Quote& quote, std::span<std::byte> buffer)
    {
        if (buffer.size() < QUOTE_FRAME_SIZE) {
            throw std::runtime_error(
                "Buffer too small for Quote frame"
            );
        }

        std::size_t offset = 0;

        // -----------------
        // Frame header
        // -----------------

        offset += write_u16(
            buffer.subspan(offset),
            QUOTE_BODY_SIZE
        );

        offset += write_u8(
            buffer.subspan(offset),
            static_cast<std::uint8_t>(
                MessageType::Quote
            )
        );

        offset += write_u8(
            buffer.subspan(offset),
            PROTOCOL_VERSION
        );

        // -----------------
        // Quote body
        // -----------------

        offset += write_symbol(
            buffer.subspan(offset),
            quote.symbol
        );

        offset += write_u64(
            buffer.subspan(offset),
            static_cast<std::uint64_t>(
                quote.timestamp.count()
            )
        );

        offset += write_u32(
            buffer.subspan(offset),
            quote.bidQty
        );

        offset += write_i64(
            buffer.subspan(offset),
            quote.bidPrice
        );

        offset += write_u32(
            buffer.subspan(offset),
            quote.askQty
        );

        offset += write_i64(
            buffer.subspan(offset),
            quote.askPrice
        );

        return offset;
    }

    std::size_t encode_trade(const Trade& trade, std::span<std::byte> buffer)
    {
        if (buffer.size() < TRADE_FRAME_SIZE) {
            throw std::runtime_error(
                "Buffer too small for Trade frame"
            );
        }

        if (trade.aggressor != 'B' &&
            trade.aggressor != 'S' &&
            trade.aggressor != '?')
        {
            throw std::runtime_error(
                "Invalid trade aggressor"
            );
        }

        std::size_t offset = 0;

        // ----------------
        // Header
        // ----------------

        offset += write_u16(
            buffer.subspan(offset),
            TRADE_BODY_SIZE
        );

        offset += write_u8(
            buffer.subspan(offset),
            static_cast<std::uint8_t>(
                MessageType::Trade
            )
        );

        offset += write_u8(
            buffer.subspan(offset),
            PROTOCOL_VERSION
        );

        // ----------------
        // Trade body
        // ----------------

        offset += write_symbol(
            buffer.subspan(offset),
            trade.symbol
        );

        offset += write_u64(
            buffer.subspan(offset),
            static_cast<std::uint64_t>(
                trade.timestamp.count()
            )
        );

        offset += write_u32(
            buffer.subspan(offset),
            trade.qty
        );

        offset += write_i64(
            buffer.subspan(offset),
            trade.price
        );

        offset += write_u8(
            buffer.subspan(offset),
            static_cast<std::uint8_t>(
                trade.aggressor
            )
        );

        offset += write_i64(
            buffer.subspan(offset),
            trade.id
        );

        return offset;
    }

    std::size_t encode_new_order(const NewOrder& order, std::span<std::byte> buffer)
    {
        if (buffer.size() < NEW_ORDER_FRAME_SIZE) {
            throw std::runtime_error("Buffer too small for NewOrder frame");
        }

        if (order.status != 'A' && order.status != 'R') {
            throw std::runtime_error("Invalid NewOrder status");
        }

        if (order.side != 'B' && order.side != 'S' && order.side != '?') {
            throw std::runtime_error("Invalid NewOrder side");
        }

        std::size_t offset = 0;

        // Header
        offset += write_u16(
            buffer.subspan(offset),
            NEW_ORDER_BODY_SIZE
        );

        offset += write_u8(
            buffer.subspan(offset),
            static_cast<std::uint8_t>(MessageType::NewOrder)
        );

        offset += write_u8(
            buffer.subspan(offset),
            PROTOCOL_VERSION
        );

        // Body
        offset += write_u64(
            buffer.subspan(offset),
            order.client_order_id
        );

        offset += write_symbol(
            buffer.subspan(offset),
            order.symbol
        );

        offset += write_u8(
            buffer.subspan(offset),
            static_cast<std::uint8_t>(order.status)
        );

        offset += write_u64(
            buffer.subspan(offset),
            static_cast<std::uint64_t>(order.timestamp.count())
        );

        offset += write_i64(
            buffer.subspan(offset),
            order.trade_id
        );

        offset += write_u8(
            buffer.subspan(offset),
            static_cast<std::uint8_t>(order.side)
        );

        offset += write_u32(
            buffer.subspan(offset),
            order.qty
        );

        offset += write_i64(
            buffer.subspan(offset),
            order.limit_price
        );

        return offset;
    }

    std::size_t encode_heartbeat(const Heartbeat& heartbeat, std::span<std::byte> buffer)
    {
        constexpr std::size_t body_size = 8;
        constexpr std::size_t frame_size = HEADER_SIZE + body_size;

        if (buffer.size() < frame_size) {
            throw std::runtime_error("Buffer too small for Heartbeat");
        }

        std::size_t offset = 0;

        offset += write_u16(
            buffer.subspan(offset),
            static_cast<std::uint16_t>(body_size)
        );

        buffer[offset++] = static_cast<std::byte>(MessageType::Heartbeat);

        buffer[offset++] = static_cast<std::byte>(PROTOCOL_VERSION);

        offset += write_u64(
            buffer.subspan(offset),
            static_cast<std::uint64_t>(
                heartbeat.timestamp.count()
            )
        );

        return offset;
    }

    std::size_t encode_session_control(const SessionControl& session, std::span<std::byte> buffer)
    {
        constexpr std::size_t body_size = 9;
        constexpr std::size_t frame_size = HEADER_SIZE + body_size;

        if (buffer.size() < frame_size) {
            throw std::runtime_error(
                "Buffer too small for SessionControl"
            );
        }

        std::size_t offset = 0;

        offset += write_u16(
            buffer.subspan(offset),
            static_cast<std::uint16_t>(body_size)
        );

        buffer[offset++] = static_cast<std::byte>(MessageType::SessionControl);

        buffer[offset++] = static_cast<std::byte>(PROTOCOL_VERSION);

        offset += write_u64(
            buffer.subspan(offset),
            static_cast<std::uint64_t>(
                session.timestamp.count()
            )
        );

        buffer[offset++] =
            static_cast<std::byte>(session.state);

        return offset;
    }

} // namespace slipstream::codec