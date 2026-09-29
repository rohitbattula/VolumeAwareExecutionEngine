#pragma once

#include <sys/socket.h>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

class TcpClient
{
public:
    TcpClient(const std::string& host, std::uint16_t port);

    ~TcpClient();

    TcpClient(const TcpClient&) = delete;
    TcpClient& operator=(const TcpClient&) = delete;

    void send_all(std::span<const std::byte> data);

    ssize_t recv_some(std::span<std::byte> buffer);

    void shutdown();

private:
    int fd_{-1};
};
