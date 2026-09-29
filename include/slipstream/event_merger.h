#pragma once

#include "slipstream/market_types.h"
#include "slipstream/stream_channel.h"

#include <functional>

class EventMerger {
public:
    EventMerger(StreamChannel<Quote>& md_channel, StreamChannel<Trade>& oe_channel);

    void run(std::function<void(const Quote&)> on_quote, std::function<void(const Trade&)> on_trade);

private:
    StreamChannel<Quote>& md_channel_;
    StreamChannel<Trade>& oe_channel_;
};