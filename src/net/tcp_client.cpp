#include "../../include/slipstream/net/tcp_client.h"

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <string>

TcpClient::TcpClient(const std::string& host, std::uint16_t port)
{
    fd_ = ::socket(
        AF_INET,
        SOCK_STREAM,
        0
    );

    if (fd_ < 0) {
        throw std::runtime_error(
            std::string("socket() failed: ") +
            std::strerror(errno)
        );
    }

    sockaddr_in address{};

    address.sin_family = AF_INET;
    address.sin_port = htons(port);

    if (::inet_pton(
            AF_INET,
            host.c_str(),
            &address.sin_addr
        ) != 1)
    {
        ::close(fd_);
        fd_ = -1;

        throw std::runtime_error(
            "Invalid IPv4 address: " + host
        );
    }

    if (::connect(
            fd_,
            reinterpret_cast<sockaddr*>(&address),
            sizeof(address)
        ) < 0)
    {
        ::close(fd_);
        fd_ = -1;

        throw std::runtime_error(
            std::string("connect() failed: ") +
            std::strerror(errno)
        );
    }
}

TcpClient::~TcpClient()
{
    if (fd_ >= 0) {
        ::close(fd_);
    }
}

void TcpClient::send_all(std::span<const std::byte> data)
{
    std::size_t total_sent = 0;

    while (total_sent < data.size()) {

        const auto sent =
            ::send(
                fd_,
                data.data() + total_sent,
                data.size() - total_sent,
                0
            );

        if (sent < 0) {
            throw std::runtime_error(std::string("send() failed: ") + std::strerror(errno));
        }

        if (sent == 0) {
            throw std::runtime_error("send() returned 0");
        }

        total_sent += static_cast<std::size_t>(sent);
    }
}

ssize_t TcpClient::recv_some(std::span<std::byte> buffer)
{
    return ::recv(fd_, buffer.data(), buffer.size(), 0);
}

void TcpClient::shutdown()
{
    if (fd_ >= 0) {
        ::shutdown(fd_, SHUT_RDWR);
    }
}