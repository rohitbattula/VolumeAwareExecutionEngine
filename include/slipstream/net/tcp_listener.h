#pragma once

#include <cstdint>
#include <string>

class TcpListener
{
public:
    TcpListener(const std::string& host, std::uint16_t port);

    ~TcpListener();

    TcpListener(const TcpListener&) = delete;
    TcpListener& operator=(const TcpListener&) = delete;

    int accept_client();

private:
    int fd_{-1};
};