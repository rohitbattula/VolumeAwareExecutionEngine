#include "slipstream/execution_stats.h"

#include <iomanip>
#include <iostream>

static std::int64_t percentile(
    const std::vector<std::int64_t>& sorted,
    double p)
{
    if (sorted.empty()) {
        return 0;
    }

    const auto index =
        static_cast<std::size_t>(
            p * static_cast<double>(sorted.size() - 1)
        );

    return sorted[index];
}

void ExecutionStats::record(const Trade& trade,
                            const DecisionResult& result)
{
    ++total_trades_;

    if (!result.accepted) {
        ++rejected_trades_;
        return;
    }

    ++accepted_trades_;
    accepted_qty_ += trade.qty;

    accepted_notional_ +=
        static_cast<__int128>(trade.price) * trade.qty;
}

void ExecutionStats::print(const std::string& symbol, std::int64_t session_vwap, std::uint64_t market_qty) const
{
    std::cout << "\n========== EXECUTION REPORT ==========\n";

    std::cout << "Symbol:             " << symbol << '\n';
    std::cout << "Trades evaluated:   " << total_trades_ << '\n';
    std::cout << "Accepted trades:    " << accepted_trades_ << '\n';
    std::cout << "Rejected trades:    " << rejected_trades_ << '\n';
    std::cout << "Accepted quantity:  " << accepted_qty_ << '\n';

    std::cout << std::fixed << std::setprecision(4);

    if (market_qty > 0) {
        const double participation =
            static_cast<double>(accepted_qty_) /
            static_cast<double>(market_qty) *
            100.0;

        std::cout << "Participation:      "
                  << participation
                  << "%\n";
    }
    else {
        std::cout << "Participation:      N/A\n";
    }

    std::cout << "Session VWAP:       "
              << session_vwap / 10000.0
              << '\n';

    if (accepted_qty_ > 0) {
        const auto avg_fill_price =
            static_cast<std::int64_t>(
                accepted_notional_ / accepted_qty_
            );

        const double slippage_bps =
            (static_cast<double>(avg_fill_price - session_vwap)
             / static_cast<double>(session_vwap))
            * 10'000.0;

        std::cout << "Average fill price: "
                  << avg_fill_price / 10000.0
                  << '\n';

        std::cout << "Slippage vs VWAP:   "
                  << slippage_bps
                  << " bps\n";
    }
    else {
        std::cout << "Average fill price: N/A\n";
        std::cout << "Slippage vs VWAP:   N/A\n";
    }

    if (!tick_to_order_ns_.empty()) {
        auto latencies = tick_to_order_ns_;

        std::sort(latencies.begin(), latencies.end());

        const auto p50 = percentile(latencies, 0.50);
        const auto p99 = percentile(latencies, 0.99);
        const auto p999 = percentile(latencies, 0.999);

        std::cout << "Tick-to-order p50:   "
                  << p50 / 1000.0
                  << " us\n";

        std::cout << "Tick-to-order p99:   "
                  << p99 / 1000.0
                  << " us\n";

        std::cout << "Tick-to-order p99.9: "
                  << p999 / 1000.0
                  << " us\n";
    }
    else {
        std::cout << "Tick-to-order:       N/A\n";
    }

    std::cout << "======================================\n";
}

void ExecutionStats::record_tick_to_order(std::int64_t latency_ns)
{
    tick_to_order_ns_.push_back(latency_ns);
}