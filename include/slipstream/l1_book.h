//
// Created by rohit on 9/13/26.
//

#pragma once

#include "slipstream/market_types.h"

#include <chrono>
#include <cstdint>

class L1Book
{
public:
    void update(const Quote& quote);

    bool initialized() const;

    std::int64_t bid_price() const;
    std::uint32_t bid_qty() const;

    std::int64_t ask_price() const;
    std::uint32_t ask_qty() const;

    std::chrono::nanoseconds timestamp() const;

private:
    bool initialized_{false};

    std::int64_t bid_price_{0};
    std::uint32_t bid_qty_{0};

    std::int64_t ask_price_{0};
    std::uint32_t ask_qty_{0};

    std::chrono::nanoseconds timestamp_{0};
};
