//
// Created by rohit on 9/1/26.
//

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include "slipstream/market_types.h"

namespace slipstream::codec
{

    std::uint8_t read_u8(std::span<const std::byte> buffer);

    std::uint16_t read_u16(std::span<const std::byte> buffer);

    std::uint32_t read_u32(std::span<const std::byte> buffer);

    std::uint64_t read_u64(std::span<const std::byte> buffer);

    std::int64_t read_i64(std::span<const std::byte> buffer);

    std::string read_symbol(std::span<const std::byte> buffer);

    Quote decode_quote(std::span<const std::byte> frame);

    Trade decode_trade(std::span<const std::byte> frame);

    NewOrder decode_new_order(std::span<const std::byte> frame);

    Heartbeat decode_heartbeat(std::span<const std::byte> buffer);

    SessionControl decode_session_control(std::span<const std::byte> buffer);

}
