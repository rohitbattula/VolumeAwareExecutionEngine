#pragma once

#include <cstddef>
#include <cstdint>

namespace slipstream::codec
{

    enum class MessageType : std::uint8_t
    {
        Quote          = 1,
        Trade          = 2,
        Heartbeat      = 3,
        SessionControl = 4,
        NewOrder       = 10,
        ExecReport     = 11
    };

    constexpr std::uint8_t PROTOCOL_VERSION = 1;

    constexpr std::size_t SYMBOL_SIZE = 12;

    constexpr std::uint16_t QUOTE_BODY_SIZE = 44;

    constexpr std::size_t HEADER_SIZE = 4;

    constexpr std::size_t QUOTE_FRAME_SIZE = HEADER_SIZE + QUOTE_BODY_SIZE;

    constexpr std::uint16_t TRADE_BODY_SIZE = 41;

    constexpr std::size_t TRADE_FRAME_SIZE = HEADER_SIZE + TRADE_BODY_SIZE;

    constexpr std::uint16_t NEW_ORDER_BODY_SIZE = 50;
    
    constexpr std::size_t NEW_ORDER_FRAME_SIZE = HEADER_SIZE + NEW_ORDER_BODY_SIZE;

}