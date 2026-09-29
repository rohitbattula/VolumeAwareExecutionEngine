#pragma once

#include "slipstream/config.h"
#include "slipstream/l1_book.h"
#include "slipstream/market_types.h"

#include <chrono>
#include <cstdint>

struct DecisionResult {
    bool accepted{false};
    char side{'?'};
    const char* reason{"UNKNOWN"};
};

class DecisionEngine {
public:
    explicit DecisionEngine(const Config& config);

    void on_quote(const Quote& quote);

    DecisionResult evaluate(const Trade& trade, const L1Book& book, std::int64_t vwap);

    std::uint64_t market_qty() const;

private:
    char infer_side(const Trade& trade, const L1Book& book) const;

    bool warmup_complete(std::chrono::nanoseconds now) const;

    bool buy_band_pass(std::int64_t ask, std::int64_t vwap) const;
    bool sell_band_pass(std::int64_t bid, std::int64_t vwap) const;
    bool participation_pass(std::uint32_t new_qty) const;

    std::uint32_t max_quantity_;
    std::chrono::nanoseconds vwap_window_;

    std::int64_t band_bps_x100_;

    std::uint64_t quote_count_{0};
    std::chrono::nanoseconds first_quote_timestamp_{0};
    bool seen_first_quote_{false};

    std::uint64_t market_qty_{0};
    std::uint64_t executed_qty_{0};

    std::uint64_t participation_cap_ppm_;
};