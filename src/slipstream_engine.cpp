#include "slipstream/slipstream_engine.h"

#include <poll.h>
#include <unistd.h>
#include <chrono>
#include <iostream>

SlipstreamEngine::SlipstreamEngine(const Config& config)
    : config_(config),
      md_transport_(config.md_host, config.md_port),
      oe_transport_(config.oe_host, config.oe_port),
      merger_(md_channel_, oe_channel_),
      vwap_(std::chrono::milliseconds(config.vwap_window_ms)),
      decision_engine_(config)
{
}


void SlipstreamEngine::run()
{
    std::thread md_thread(&SlipstreamEngine::start_md, this);
    std::thread oe_thread(&SlipstreamEngine::start_oe, this);
    std::thread control_thread(&SlipstreamEngine::control_loop, this);
    std::thread heartbeat_thread(&SlipstreamEngine::heartbeat_loop, this);

    merger_.run(
        [this](const Quote& quote) {
            process_quote(quote);
        },
        [this](const Trade& trade) {
            process_trade(trade);
        }
    );

    state_.store(EngineState::Closed);

    // Wake any transport still blocked in recv().
    md_transport_.stop();
    oe_transport_.stop();

    md_thread.join();
    oe_thread.join();
    control_thread.join();
    heartbeat_thread.join();

    if (!vwap_.empty()) {
        stats_.print(
            config_.symbol,
            vwap_.vwap(),
            decision_engine_.market_qty()
        );
    }

    std::cout << "Both streams completed\n";
}

void SlipstreamEngine::start_md()
{
    md_transport_.start(
        [this](const Quote& quote) {
            md_channel_.push(quote);
        }
    );

    md_channel_.mark_done();
    state_.store(EngineState::Closed);

    std::cout << "[SHUTDOWN] MD connection ended\n";

    oe_transport_.stop();
}

void SlipstreamEngine::start_oe()
{
    oe_transport_.start(
        [this](const Trade& trade) {
            oe_channel_.push(trade);
        }
    );

    oe_channel_.mark_done();
    state_.store(EngineState::Closed);

    std::cout << "[SHUTDOWN] OE connection ended\n";

    md_transport_.stop();
}

void SlipstreamEngine::process_quote(const Quote& quote)
{
    if (quote.symbol != config_.symbol) {
        return;
    }

    book_.update(quote);
    vwap_.add_quote(quote);
    decision_engine_.on_quote(quote);

}

void SlipstreamEngine::process_trade(const Trade& trade)
{

    if (trade.symbol != config_.symbol) {
        return;
    }

    const auto state = state_.load();

    if (state == EngineState::Halted) {
        return;
    }

    if (state == EngineState::Closed) {
        return;
    }

    if (vwap_.empty()) {
        return;
    }

    const auto tick_start = std::chrono::steady_clock::now();

    const std::int64_t current_vwap = vwap_.vwap();

    const DecisionResult result =
        decision_engine_.evaluate(trade, book_, current_vwap);

    stats_.record(trade, result);

    NewOrder order{
        .client_order_id = next_client_order_id_++,
        .symbol = trade.symbol,
        .status = result.accepted ? 'A' : 'R',
        .timestamp = trade.timestamp,   // keep as-is for now
        .trade_id = trade.id,
        .side = result.side,
        .qty = trade.qty,
        .limit_price = trade.price
    };

    oe_transport_.send_new_order(order);

    const auto tick_end =
    std::chrono::steady_clock::now();

    const auto latency_ns =
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            tick_end - tick_start
        ).count();

    stats_.record_tick_to_order(latency_ns);
    
}

void SlipstreamEngine::control_loop()
{
    while (state_.load() != EngineState::Closed) {
        pollfd input{
            .fd = STDIN_FILENO,
            .events = POLLIN,
            .revents = 0
        };

        const int result = ::poll(&input, 1, 100);

        if (result < 0) {
            std::cerr << "[CONTROL] poll failed\n";
            break;
        }

        if (result == 0) {
            continue;
        }

        if (input.revents & (POLLHUP | POLLERR | POLLNVAL)) {
            break;
        }

        if (!(input.revents & POLLIN)) {
            continue;
        }

        std::string command;

        if (!std::getline(std::cin, command)) {
            break;
        }

        SessionControl session{};

        session.timestamp =
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::system_clock::now().time_since_epoch()
            );

        if (command == "HALT") {
            state_.store(EngineState::Halted);
            session.state = SessionState::Halt;

            oe_transport_.send_session_control(session);
            std::cout << "[CONTROL] HALT\n";
        }
        else if (command == "OPEN") {
            state_.store(EngineState::Open);
            session.state = SessionState::Open;

            oe_transport_.send_session_control(session);
            std::cout << "[CONTROL] OPEN\n";
        }
        else if (command == "CLOSE") {
            state_.store(EngineState::Closed);
            session.state = SessionState::Close;

            oe_transport_.send_session_control(session);
            std::cout << "[CONTROL] CLOSE\n";

            md_transport_.stop();
            oe_transport_.stop();
            break;
        }
        else {
            std::cout
                << "Unknown command. Use OPEN, HALT, or CLOSE\n";
        }
    }
}

void SlipstreamEngine::heartbeat_loop()
{
    using namespace std::chrono_literals;

    constexpr std::int64_t HEARTBEAT_INTERVAL_NS = 5'000'000'000LL;

    std::int64_t last_heartbeat_sent_ns = 0;

    while (state_.load() != EngineState::Closed) {
        std::this_thread::sleep_for(100ms);

        if (!oe_transport_.connected()) {
            continue;
        }

        const auto now_steady_ns =
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now().time_since_epoch()
            ).count();

        const auto last_receive_ns =
            oe_transport_.last_receive_ns();

        const auto idle_ns =
            now_steady_ns - last_receive_ns;

        if (idle_ns < HEARTBEAT_INTERVAL_NS) {
            continue;
        }

        // Don't send one every 100 ms while stale.
        if (last_heartbeat_sent_ns != 0 &&
            now_steady_ns - last_heartbeat_sent_ns
                < HEARTBEAT_INTERVAL_NS) {
            continue;
                }

        Heartbeat heartbeat{
            .timestamp =
                std::chrono::duration_cast<std::chrono::nanoseconds>(
                    std::chrono::system_clock::now()
                        .time_since_epoch()
                )
        };

        try {
            oe_transport_.send_heartbeat(heartbeat);

            last_heartbeat_sent_ns = now_steady_ns;

            std::cout
                << "[HEARTBEAT] OE inactive for >= 5 seconds, "
                << "heartbeat sent\n";
        }
        catch (const std::exception& e) {
            if (state_.load() != EngineState::Closed) {
                std::cerr
                    << "[HEARTBEAT] send failed: "
                    << e.what()
                    << '\n';
            }
        }
    }
}