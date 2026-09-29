#include "slipstream/replayScheduler.h"

#include <chrono>
#include <stdexcept>
#include <thread>

ReplayScheduler::ReplayScheduler(std::chrono::nanoseconds csv_start, std::uint64_t sync_interval_ms, std::uint64_t safety_margin_ms)
    : csv_start_(csv_start)
{
    if (sync_interval_ms == 0) {
        throw std::invalid_argument("sync_interval_ms must be greater than zero");
    }

    const auto wall_now = std::chrono::system_clock::now();
    const auto steady_now = std::chrono::steady_clock::now();

    const auto wall_now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(wall_now.time_since_epoch());

    const auto interval = std::chrono::milliseconds(sync_interval_ms);
    const auto safety_margin = std::chrono::milliseconds(safety_margin_ms);

    const auto elapsed_count = wall_now_ms.count();
    const auto interval_count = interval.count();

    auto next_boundary_count =
        ((elapsed_count / interval_count) + 1) * interval_count;

    auto next_boundary = std::chrono::milliseconds(next_boundary_count);

    if (next_boundary - wall_now_ms < safety_margin) {
        next_boundary += interval;
    }

    const auto delay = next_boundary - wall_now_ms;

    replay_start_ = steady_now + delay;
}

void ReplayScheduler::wait_until(std::chrono::nanoseconds event_time) const
{
    const auto offset = event_time - csv_start_;
    const auto target = replay_start_ + offset;

    std::this_thread::sleep_until(target);
}