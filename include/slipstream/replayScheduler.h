#pragma once

#include <chrono>
#include <cstdint>

class ReplayScheduler
{
public:
    ReplayScheduler(std::chrono::nanoseconds csv_start, std::uint64_t sync_interval_ms, std::uint64_t safety_margin_ms = 1000);

    void wait_until(std::chrono::nanoseconds event_time) const;

private:
    std::chrono::nanoseconds csv_start_;

    std::chrono::steady_clock::time_point replay_start_;
};