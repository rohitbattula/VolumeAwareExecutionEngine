#include "slipstream/decision_engine.h"

#include <cmath>

DecisionEngine::DecisionEngine(const Config& config)
    : max_quantity_(config.max_quantity),
      vwap_window_(std::chrono::milliseconds(config.vwap_window_ms)),
      band_bps_x100_(static_cast<std::int64_t>(
          std::llround(config.band_bps * 100.0))),
      participation_cap_ppm_(static_cast<std::uint64_t>(
          std::llround(config.participation_cap * 1'000'000.0)))
{
}

void DecisionEngine::on_quote(const Quote& quote)
{
    if (!seen_first_quote_) {
        first_quote_timestamp_ = quote.timestamp;
        seen_first_quote_ = true;
    }

    ++quote_count_;

    market_qty_ += quote.bidQty;
    market_qty_ += quote.askQty;
}
bool DecisionEngine::warmup_complete(std::chrono::nanoseconds now) const
{
    if (!seen_first_quote_) {
        return false;
    }

    if (quote_count_ < 10) {
        return false;
    }

    return now - first_quote_timestamp_ >= vwap_window_;
}

char DecisionEngine::infer_side(const Trade& trade, const L1Book& book) const
{
    if (trade.price >= book.ask_price()) {
        return 'B';
    }

    if (trade.price <= book.bid_price()) {
        return 'S';
    }

    return '?';
}

bool DecisionEngine::buy_band_pass(std::int64_t ask,
                                   std::int64_t vwap) const
{
    constexpr std::int64_t SCALE = 1'000'000;

    const __int128 lhs =
        static_cast<__int128>(ask) * SCALE;

    const __int128 rhs =
        static_cast<__int128>(vwap) *
        (SCALE - band_bps_x100_);

    return lhs <= rhs;
}

bool DecisionEngine::sell_band_pass(std::int64_t bid,
                                    std::int64_t vwap) const
{
    constexpr std::int64_t SCALE = 1'000'000;

    const __int128 lhs =
        static_cast<__int128>(bid) * SCALE;

    const __int128 rhs =
        static_cast<__int128>(vwap) *
        (SCALE + band_bps_x100_);

    return lhs >= rhs;
}

DecisionResult DecisionEngine::evaluate(const Trade& trade,
                                        const L1Book& book,
                                        std::int64_t vwap)
{
    if (!book.initialized()) {
        return {false, '?', "NO_L1"};
    }

    const char side = infer_side(trade, book);

    if (!warmup_complete(trade.timestamp)) {
        return {false, side, "WARMUP"};
    }

    if (trade.qty > max_quantity_) {
        return {false, side, "MAX_QUANTITY"};
    }

    if (side == '?') {
        return {false, '?', "UNKNOWN_SIDE"};
    }


    if (side == 'B') {
        if (!buy_band_pass(book.ask_price(), vwap)) {
            return {false, side, "BAND"};
        }
    }
    else {
        if (!sell_band_pass(book.bid_price(), vwap)) {
            return {false, side, "BAND"};
        }
    }

    if (!participation_pass(trade.qty)) {
        return {false, side, "PARTICIPATION"};
    }

    executed_qty_ += trade.qty;

    return {true, side, "ACCEPTED"};
}

bool DecisionEngine::participation_pass(std::uint32_t new_qty) const
{
    if (market_qty_ == 0) {
        return false;
    }

    constexpr std::uint64_t SCALE = 1'000'000;

    const __int128 new_executed =
        static_cast<__int128>(executed_qty_) + new_qty;

    const __int128 lhs =
        new_executed * SCALE;

    const __int128 rhs =
        static_cast<__int128>(market_qty_) *
        participation_cap_ppm_;

    return lhs <= rhs;
}

std::uint64_t DecisionEngine::market_qty() const
{
    return market_qty_;
}