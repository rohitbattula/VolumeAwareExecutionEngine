//
// Created by rohit on 8/28/26.
//

#include "slipstream/timestamp.h"
#include <stdexcept>
#include <cstdint>

std::chrono::nanoseconds parseTimestamp(std::string_view value) {

    if (value.size() < 12) {
        throw std::runtime_error("invalid timestamp format");
    }

    const int hours =
        (value[0] - '0') * 10 +
        (value[1] - '0');

    const int minutes =
        (value[3] - '0') * 10 +
        (value[4] - '0');

    const int seconds =
        (value[6] - '0') * 10 +
        (value[7] - '0');

    const int milliseconds =
        (value[9] - '0') * 100 +
        (value[10] - '0') * 10 +
        (value[11] - '0');

    if (hours < 0 || hours > 23 ||
        minutes < 0 || minutes > 59 ||
        seconds < 0 || seconds > 59 ||
        milliseconds < 0 || milliseconds > 999)
    {
        throw std::runtime_error("Timestamp value out of range");
    }

    return std::chrono::hours(hours)
         + std::chrono::minutes(minutes)
         + std::chrono::seconds(seconds)
         + std::chrono::milliseconds(milliseconds);
}