#include "slipstream/transport/tcp_feed_transport.h"

#include "slipstream/codec/decoder.h"
#include "slipstream/codec/stream_decoder.h"

#include <array>
#include <cstddef>
#include <iostream>
#include <span>
#include <stdexcept>

#include <sys/socket.h>
#include <unistd.h>

TcpFeedTransport::TcpFeedTransport(const std::string& host, std::uint16_t port)
    : listener_(host, port)
{
}


TcpFeedTransport::~TcpFeedTransport()
{
    stop();
}


void TcpFeedTransport::start(std::function<void(const Quote&)> on_message)
{
    running_ = true;

    std::cout
        << "Waiting for market data connection\n";

    client_fd_ =
        listener_.accept_client();

    std::cout
        << "Market data client connected\n";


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
                "Market data recv() failed"
            );
        }


        if (received == 0)
        {
            std::cout
                << "Market data client disconnected\n";

            break;
        }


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


            Quote quote =
                slipstream::codec::decode_quote(
                    frame
                );


            on_message(quote);
        }
    }


    if (client_fd_ >= 0)
    {
        ::close(client_fd_);

        client_fd_ = -1;
    }


    running_ = false;
}


void TcpFeedTransport::stop()
{
    running_ = false;


    if (client_fd_ >= 0)
    {

        ::shutdown(
            client_fd_,
            SHUT_RDWR
        );
    }
}