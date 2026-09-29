//
// Created by rohit on 8/19/26.
//

#include <cstdint>
#include <string>
#include <string_view>
#include <stdexcept>

std::int64_t parsePrice(std::string_view value) {
    //making price into a fixed component by multiplying it by 10000
    const auto dot = value.find('.');

    std::int64_t whole = 0;
    std::int64_t fraction = 0;

    if (dot == std::string_view::npos) {
        return std::stoll(std::string(value))*10000;
    }

    whole = std::stoll(std::string(value.substr(0, dot)));

    auto fractional_part = value.substr(dot + 1);

    if (fractional_part.size() > 4) {
        throw std::runtime_error("Price has more than 4 decimal places");
    }

    fraction = fractional_part.empty()
        ? 0
        : std::stoll(std::string(fractional_part));

    for (std::size_t i = fractional_part.size(); i < 4; ++i) {
        fraction *= 10;
    }

    return whole * 10'000 + fraction;


};
