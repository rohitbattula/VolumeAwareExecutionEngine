#pragma once

#include "../net/tcp_listener.h"
#include "slipstream/transport/feed_transport.h"

#include <atomic>
#include <cstdint>
#include <functional>
#include <string>

class TcpFeedTransport : public IFeedTransport
{
public:
    TcpFeedTransport(const std::string& host, std::uint16_t port);

    ~TcpFeedTransport() override;

    TcpFeedTransport(const TcpFeedTransport&) = delete;
    TcpFeedTransport& operator=(const TcpFeedTransport&) = delete;

    void start(std::function<void(const Quote&)> on_message) override;

    void stop() override;

private:
    TcpListener listener_;

    int client_fd_{-1};

    std::atomic<bool> running_{false};
};