#include "Socket.h"
#include <unistd.h>
#include <sys/socket.h>
#include "utils/Logger.h"
#include <stdexcept>
#include <utility>

Socket::Socket()
{
    _fd = socket(AF_INET, SOCK_STREAM, 0);
    if (_fd == -1)
    {
        Logger::error("File descriptor has failed to create");
        throw std::runtime_error("Failed to create socket");
    }
}

Socket::Socket(Socket&& other) noexcept : _fd(other._fd), _ip(std::move(other._ip))
{
    other._fd = -1;
}

Socket::Socket(const int fd, std::string ip) noexcept : _fd(fd), _ip(std::move(ip))
{
}

Socket& Socket::operator=(Socket&& other) noexcept
{
    if (this != &other)
    {
        close(_fd);
        _fd = other._fd;
        other._fd = -1;
        _ip = std::move(other._ip);
    }

    return *this;
}

ssize_t Socket::send(const void* buf, const size_t n, const int flags)
{
    return ::send(_fd, buf, n, flags);
}

ssize_t Socket::recv(void* buf, const size_t n, const int flags)
{
    return ::recv(_fd, buf, n, flags);
}

int Socket::getFd() const
{
    return _fd;
}

std::string Socket::getIp() const
{
    return _ip;
}

void Socket::setTimeOut(const int tv_sec) const
{
    const timeval time_out {tv_sec, 0};
    setsockopt(_fd, SOL_SOCKET, SO_RCVTIMEO, &time_out, sizeof(time_out));
}

Socket::~Socket()
{
    if (_fd != -1)
    {
        close(_fd);
    }
}
