#pragma once

#include "../net/tcp_listener.h"
#include "slipstream/transport/oe_transport.h"

#include <atomic>
#include <cstdint>
#include <functional>
#include <string>

class TcpOeTransport : public IOeTransport
{
public:
    TcpOeTransport(const std::string& host, std::uint16_t port);

    ~TcpOeTransport() override;

    TcpOeTransport(const TcpOeTransport&) = delete;
    TcpOeTransport& operator=(const TcpOeTransport&) = delete;

    void start(std::function<void(const Trade&)> on_message) override;

    void stop() override;

    void send_new_order(const NewOrder& order);

    void send_heartbeat(const Heartbeat& heartbeat);
    void send_session_control(const SessionControl& session);

    bool connected() const;
    std::int64_t last_receive_ns() const;

private:
    TcpListener listener_;

    int client_fd_{-1};

    std::atomic<bool> running_{false};

    std::mutex send_mutex_;

    std::atomic<bool> connected_{false};
    std::atomic<std::int64_t> last_receive_ns_{0};
};