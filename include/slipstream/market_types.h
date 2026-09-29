//
// Created by rohit on 8/19/26.
//

#pragma once
#include <chrono>
#include <cstdint>
#include <string>

struct Quote {
    std::chrono::nanoseconds timestamp;
    std::string symbol;

    std::int64_t bidPrice;
    std::uint32_t bidQty;

    std::int64_t askPrice;
    std::uint32_t askQty;
};

struct Trade {
    std::chrono::nanoseconds timestamp;
    std::string symbol;

    std::int64_t price;
    std::uint32_t qty;

    char aggressor;
    std::int64_t id;

};

struct NewOrder {
    std::uint64_t client_order_id;
    std::string symbol;
    char status;
    std::chrono::nanoseconds timestamp;
    std::int64_t trade_id;
    char side;
    std::uint32_t qty;
    std::int64_t limit_price;
};

struct Heartbeat {
    std::chrono::nanoseconds timestamp;
};

enum class SessionState : std::uint8_t {
    Open = 0,
    Halt = 1,
    Close = 2
};

struct SessionControl {
    std::chrono::nanoseconds timestamp;
    SessionState state;
};
