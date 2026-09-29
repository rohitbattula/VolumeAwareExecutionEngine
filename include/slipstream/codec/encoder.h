//
// Created by rohit on 8/31/26.
//

#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <span>
#include "slipstream/market_types.h"

namespace slipstream::codec {
    std::size_t write_u8(std::span<std::byte> buffer, std::uint8_t value);
    std::size_t write_u16(std::span<std::byte> buffer, std::uint16_t value);
    std::size_t write_u32(std::span<std::byte> buffer, std::uint32_t value);
    std::size_t write_u64(std::span<std::byte> buffer, std::uint64_t value);
    std::size_t write_i64(std::span<std::byte> buffer, std::int64_t value);
    std::size_t write_symbol(std::span<std::byte> buffer, std::string_view symbol);
    std::size_t encode_quote(const Quote& quote, std::span<std::byte> buffer);
    std::size_t encode_trade(const Trade& trade,std::span<std::byte> buffer);
    std::size_t encode_new_order(const NewOrder& order, std::span<std::byte> buffer);
    std::size_t encode_heartbeat(const Heartbeat& heartbeat, std::span<std::byte> buffer);
    std::size_t encode_session_control(const SessionControl& session, std::span<std::byte> buffer);
}
