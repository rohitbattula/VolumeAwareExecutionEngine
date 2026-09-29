#include "slipstream/event_merger.h"

EventMerger::EventMerger(StreamChannel<Quote>& md_channel, StreamChannel<Trade>& oe_channel)
    : md_channel_(md_channel),
      oe_channel_(oe_channel)
{
}

void EventMerger::run(std::function<void(const Quote&)> on_quote, std::function<void(const Trade&)> on_trade)
{
    while (true) {
        md_channel_.wait_until_ready();
        oe_channel_.wait_until_ready();

        auto md_event = md_channel_.front();
        auto oe_event = oe_channel_.front();

        bool md_finished = md_channel_.done() && !md_event.has_value();
        bool oe_finished = oe_channel_.done() && !oe_event.has_value();

        if (md_finished && oe_finished) {
            break;
        }

        if (md_finished) {
            on_trade(*oe_event);
            oe_channel_.pop();
            continue;
        }

        if (oe_finished) {
            on_quote(*md_event);
            md_channel_.pop();
            continue;
        }

        if (md_event->timestamp <= oe_event->timestamp) {
            on_quote(*md_event);
            md_channel_.pop();
        } else {
            on_trade(*oe_event);
            oe_channel_.pop();
        }
    }
}