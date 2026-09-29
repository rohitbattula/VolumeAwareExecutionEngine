#pragma once

#include "slipstream/decision_engine.h"
#include "slipstream/market_types.h"

#include <vector>
#include <cstdint>
#include <string>

class ExecutionStats {
public:
    void record(const Trade& trade, const DecisionResult& result);

    void print(const std::string& symbol, std::int64_t session_vwap, std::uint64_t market_qty) const;

    void record_tick_to_order(std::int64_t latency_ns);

private:
    std::uint64_t total_trades_{0};
    std::uint64_t accepted_trades_{0};
    std::uint64_t rejected_trades_{0};

    std::uint64_t accepted_qty_{0};

    __int128 accepted_notional_{0};

    std::vector<std::int64_t> tick_to_order_ns_;
};