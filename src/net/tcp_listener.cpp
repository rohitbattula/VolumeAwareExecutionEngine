#include "../../include/slipstream/net/tcp_listener.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <string>


TcpListener::TcpListener(const std::string& host, std::uint16_t port)
{
    // 1. Create TCP socket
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


    // 2. Allow quick reuse of the port after restart
    int opt = 1;

    if (::setsockopt(
            fd_,
            SOL_SOCKET,
            SO_REUSEADDR,
            &opt,
            sizeof(opt)
        ) < 0)
    {
        ::close(fd_);
        fd_ = -1;

        throw std::runtime_error(
            std::string("setsockopt() failed: ") +
            std::strerror(errno)
        );
    }


    // 3. Build address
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


    // 4. Bind socket to host + port
    if (::bind(
            fd_,
            reinterpret_cast<sockaddr*>(&address),
            sizeof(address)
        ) < 0)
    {
        ::close(fd_);
        fd_ = -1;

        throw std::runtime_error(
            std::string("bind() failed: ") +
            std::strerror(errno)
        );
    }


    // 5. Start listening
    if (::listen(fd_, 1) < 0) {

        ::close(fd_);
        fd_ = -1;

        throw std::runtime_error(
            std::string("listen() failed: ") +
            std::strerror(errno)
        );
    }
}


TcpListener::~TcpListener()
{
    if (fd_ >= 0) {
        ::close(fd_);
    }
}


int TcpListener::accept_client()
{
    const int client_fd =
        ::accept(
            fd_,
            nullptr,
            nullptr
        );

    if (client_fd < 0) {
        throw std::runtime_error(
            std::string("accept() failed: ") +
            std::strerror(errno)
        );
    }

    return client_fd;
}