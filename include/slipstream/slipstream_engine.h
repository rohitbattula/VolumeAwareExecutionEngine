#pragma once

#include "slipstream/config.h"
#include "slipstream/event_merger.h"
#include "slipstream/l1_book.h"
#include "slipstream/rolling_vwap.h"
#include "slipstream/stream_channel.h"
#include "slipstream/transport/tcp_feed_transport.h"
#include "slipstream/transport/tcp_oe_transport.h"
#include "slipstream/decision_engine.h"
#include "slipstream/execution_stats.h"
#include <atomic>

#include <thread>

class SlipstreamEngine {
public:
    explicit SlipstreamEngine(const Config& config);

    void control_loop();

    void heartbeat_loop();

    void run();

private:
    void start_md();
    void start_oe();

    void process_quote(const Quote& quote);
    void process_trade(const Trade& trade);

    Config config_;

    TcpFeedTransport md_transport_;
    TcpOeTransport oe_transport_;

    StreamChannel<Quote> md_channel_;
    StreamChannel<Trade> oe_channel_;

    EventMerger merger_;

    L1Book book_;
    RollingVWAP vwap_;

    DecisionEngine decision_engine_;
    std::uint64_t next_client_order_id_{1};

    ExecutionStats stats_;

    enum class EngineState {
        Open,
        Halted,
        Closed
    };

    std::atomic<EngineState> state_{EngineState::Open};
};