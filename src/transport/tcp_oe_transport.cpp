#include "slipstream/transport/tcp_oe_transport.h"

#include "slipstream/codec/decoder.h"
#include "slipstream/codec/stream_decoder.h"
#include "slipstream/codec/encoder.h"

#include <array>
#include <cstddef>
#include <iostream>
#include <span>
#include <stdexcept>
#include <chrono>

#include <sys/socket.h>
#include <unistd.h>

static std::int64_t steady_now_ns()
{
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()
    ).count();
}

TcpOeTransport::TcpOeTransport(const std::string& host, std::uint16_t port)
    : listener_(host, port)
{
}

TcpOeTransport::~TcpOeTransport()
{
    stop();
}

void TcpOeTransport::start(std::function<void(const Trade&)> on_message)
{
    running_ = true;

    std::cout << "Waiting for order-entry connection\n";

    client_fd_ = listener_.accept_client();

    connected_.store(true);
    last_receive_ns_.store(steady_now_ns());

    std::cout << "Order-entry client connected\n";

    slipstream::codec::StreamDecoder decoder;

    std::array<std::byte, 4096> recv_buffer{};

    while (running_)
    {
        const auto received =
            ::recv(
                client_fd_,
                recv_buffer.data(),
                recv_buffer.size(),
                0
            );

        if (received < 0)
        {
            if (!running_) {
                break;
            }

            throw std::runtime_error(
                "Order-entry recv() failed"
            );
        }

        if (received == 0)
        {
            std::cout << "Order-entry client disconnected\n";
            break;
        }

        last_receive_ns_.store(steady_now_ns());

        decoder.push(
            std::span<const std::byte>{
                recv_buffer.data(),
                static_cast<std::size_t>(received)
            }
        );

        while (decoder.has_frame())
        {
            auto frame =
                decoder.pop_frame();

            Trade trade =
                slipstream::codec::decode_trade(
                    frame
                );
            
            on_message(trade);
        }
    }

    if (client_fd_ >= 0)
    {
        ::close(client_fd_);
        client_fd_ = -1;
    }

    running_ = false;
    connected_.store(false);
}

void TcpOeTransport::stop()
{
    running_ = false;
    connected_.store(false);

    if (client_fd_ >= 0)
    {
        ::shutdown(
            client_fd_,
            SHUT_RDWR
        );
    }
}

void TcpOeTransport::send_new_order(const NewOrder& order)
{
    std::lock_guard<std::mutex> lock(send_mutex_);

    if (client_fd_ < 0) {
        throw std::runtime_error("OE client is not connected");
    }

    std::array<std::byte, 128> buffer{};

    const std::size_t bytes_written =
        slipstream::codec::encode_new_order(order, buffer);

    std::size_t total_sent = 0;

    while (total_sent < bytes_written) {
        const ssize_t sent = ::send(
            client_fd_,
            buffer.data() + total_sent,
            bytes_written - total_sent,
            0
        );

        if (sent < 0) {
            throw std::runtime_error("Failed to send NewOrder");
        }

        if (sent == 0) {
            throw std::runtime_error("OE connection closed during send");
        }

        total_sent += static_cast<std::size_t>(sent);
    }
}

void TcpOeTransport::send_heartbeat(const Heartbeat& heartbeat)
{
    std::array<std::byte, 64> buffer{};

    const auto size = slipstream::codec::encode_heartbeat(heartbeat, buffer);

    std::lock_guard<std::mutex> lock(send_mutex_);

    std::size_t sent = 0;

    while (sent < size) {
        const auto n = ::send(
            client_fd_,
            buffer.data() + sent,
            size - sent,
            0
        );

        if (n <= 0) {
            throw std::runtime_error("Failed to send Heartbeat");
        }

        sent += static_cast<std::size_t>(n);
    }
}

void TcpOeTransport::send_session_control(
    const SessionControl& session)
{
    std::array<std::byte, 64> buffer{};

    const auto size = slipstream::codec::encode_session_control(session, buffer);

    std::lock_guard<std::mutex> lock(send_mutex_);

    std::size_t sent = 0;

    while (sent < size) {
        const auto n = ::send(
            client_fd_,
            buffer.data() + sent,
            size - sent,
            0
        );

        if (n <= 0) {
            throw std::runtime_error(
                "Failed to send SessionControl"
            );
        }

        sent += static_cast<std::size_t>(n);
    }
}

bool TcpOeTransport::connected() const
{
    return connected_.load();
}

std::int64_t TcpOeTransport::last_receive_ns() const
{
    return last_receive_ns_.load();
}