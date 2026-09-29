#pragma once

#include "slipstream/market_types.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>

class RollingVWAP
{
public:
    explicit RollingVWAP(std::chrono::nanoseconds window);

    void add_quote(const Quote& quote);

    bool empty() const;

    std::size_t size() const;

    std::int64_t vwap() const;

private:
    struct Entry
    {
        std::chrono::nanoseconds timestamp;
        __int128 vwap_scaled;
    };

    void evict_old(std::chrono::nanoseconds current_time);

    std::chrono::nanoseconds window_;

    std::deque<Entry> quotes_;

    __int128 vwap_sum_{0};

    static constexpr std::int64_t INTERNAL_SCALE = 10'000;
};