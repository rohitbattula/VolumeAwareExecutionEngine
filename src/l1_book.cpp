#include "slipstream/l1_book.h"

#include <stdexcept>

void L1Book::update(const Quote& quote)
{
    bid_price_ = quote.bidPrice;
    bid_qty_ = quote.bidQty;

    ask_price_ = quote.askPrice;
    ask_qty_ = quote.askQty;

    timestamp_ = quote.timestamp;

    initialized_ = true;
}

bool L1Book::initialized() const
{
    return initialized_;
}

std::int64_t L1Book::bid_price() const
{
    if (!initialized_) {
        throw std::runtime_error(
            "L1 book not initialized"
        );
    }

    return bid_price_;
}

std::uint32_t L1Book::bid_qty() const
{
    if (!initialized_) {
        throw std::runtime_error(
            "L1 book not initialized"
        );
    }

    return bid_qty_;
}

std::int64_t L1Book::ask_price() const
{
    if (!initialized_) {
        throw std::runtime_error(
            "L1 book not initialized"
        );
    }

    return ask_price_;
}

std::uint32_t L1Book::ask_qty() const
{
    if (!initialized_) {
        throw std::runtime_error(
            "L1 book not initialized"
        );
    }

    return ask_qty_;
}

std::chrono::nanoseconds L1Book::timestamp() const
{
    if (!initialized_) {
        throw std::runtime_error(
            "L1 book not initialized"
        );
    }

    return timestamp_;
}
