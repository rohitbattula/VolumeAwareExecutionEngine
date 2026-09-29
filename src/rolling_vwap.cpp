#include "slipstream/rolling_vwap.h"

#include <stdexcept>


RollingVWAP::RollingVWAP(std::chrono::nanoseconds window): window_(window){
    if (window_.count() <= 0) {
        throw std::invalid_argument(
            "VWAP window must be positive"
        );
    }
}

void RollingVWAP::add_quote(const Quote& quote)
{

    evict_old(quote.timestamp);


    const std::uint64_t total_qty =
        static_cast<std::uint64_t>(quote.bidQty) +
        static_cast<std::uint64_t>(quote.askQty);



    if (total_qty == 0) {
        return;
    }


    const __int128 weighted_value =
        static_cast<__int128>(quote.bidPrice) *
        static_cast<__int128>(quote.bidQty)
        +
        static_cast<__int128>(quote.askPrice) *
        static_cast<__int128>(quote.askQty);


    const __int128 quote_vwap_scaled =
        (weighted_value *
         static_cast<__int128>(INTERNAL_SCALE))
        /
        static_cast<__int128>(total_qty);


    quotes_.push_back({
        quote.timestamp,
        quote_vwap_scaled
    });


    vwap_sum_ += quote_vwap_scaled;
}


void RollingVWAP::evict_old(std::chrono::nanoseconds current_time)
{
    const auto cutoff =
        current_time - window_;


    while (!quotes_.empty() &&
           quotes_.front().timestamp < cutoff)
    {
        vwap_sum_ -=
            quotes_.front().vwap_scaled;

        quotes_.pop_front();
    }
}


bool RollingVWAP::empty() const
{
    return quotes_.empty();
}


std::size_t RollingVWAP::size() const
{
    return quotes_.size();
}


std::int64_t RollingVWAP::vwap() const
{
    if (quotes_.empty()) {
        throw std::runtime_error(
            "VWAP unavailable: no quotes"
        );
    }

    const __int128 average_scaled =
        vwap_sum_ /
        static_cast<__int128>(quotes_.size());
    

    const __int128 rounded =
        average_scaled +
        (INTERNAL_SCALE / 2);


    return static_cast<std::int64_t>(
        rounded / INTERNAL_SCALE
    );
}