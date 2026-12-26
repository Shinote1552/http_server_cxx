#include "infrastructure/tcp_socket/tcp_socket.hpp"

#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <utility>

struct TcpSocket::Impl {
    int fd_ = -1;
    // Atomic для единообразия с Windows-версией. На Linux Interrupt = shutdown()
    // и сюда не пишет, но формальных вопросов о гонках не остаётся.
    // C++17: atomic без инициализатора НЕ зануляется {false} обязателен.
    std::atomic<bool> listening_{false};

    ~Impl() {
        if (fd_ != -1) ::close(fd_);
    }
};

TcpSocket::TcpSocket() : pImpl_(std::make_unique<Impl>()) {
}

TcpSocket::TcpSocket(std::uintptr_t nativeHandle)
    : pImpl_(std::make_unique<Impl>()) {
    pImpl_->fd_ = static_cast<int>(nativeHandle);
}

TcpSocket::~TcpSocket() = default;
TcpSocket::TcpSocket(TcpSocket&&) noexcept = default;
TcpSocket& TcpSocket::operator=(TcpSocket&&) noexcept = default;

bool TcpSocket::Listen(const std::string& address, int port) {
    addrinfo hints{};
    hints.ai_family = AF_INET;        // только IPv4
    hints.ai_socktype = SOCK_STREAM;  // TCP
    hints.ai_protocol = IPPROTO_TCP;
    hints.ai_flags = AI_PASSIVE;      // адрес для bind, не connect

    const char* node = address.empty() ? nullptr : address.c_str();
    const std::string portStr = std::to_string(port);

    addrinfo* result = nullptr;
    const int rc = getaddrinfo(node, portStr.c_str(), &hints, &result);
    if (rc != 0) {
        std::cerr << "getaddrinfo: " << gai_strerror(rc) << "\n";
        return false;
    }

    const int fd = ::socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (fd == -1) {
        std::cerr << "socket: " << std::strerror(errno) << "\n";
        freeaddrinfo(result);
        return false;
    }

    // Перезапуск сервера без ожидания TIME_WAIT. На Windows семантика другая
    // (позволяет "угнать" чужой порт) там эту опцию не ставим.
    const int one = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));

    if (::bind(fd, result->ai_addr, result->ai_addrlen) == -1) {
        std::cerr << "bind: " << std::strerror(errno) << "\n";
        ::close(fd);
        freeaddrinfo(result);
        return false;
    }
    freeaddrinfo(result);

    if (::listen(fd, SOMAXCONN) == -1) {
        std::cerr << "listen: " << std::strerror(errno) << "\n";
        ::close(fd);
        return false;
    }

    pImpl_->fd_ = fd;
    pImpl_->listening_.store(true);
    return true;
}

std::unique_ptr<ISocket> TcpSocket::Accept() {
    if (!pImpl_->listening_.load()) {
        return nullptr;
    }

    sockaddr_in clientAddr{};
    socklen_t len = sizeof(clientAddr);

    // На Linux EINTR-retry обязателен: сигналы реально прерывают syscalls.
    int fd = -1;
    for (;;) {
        fd = ::accept(pImpl_->fd_, reinterpret_cast<sockaddr*>(&clientAddr), &len);
        if (fd != -1 || errno != EINTR) {
            break;
        }
    }
    if (fd == -1) {
        return nullptr;
    }
    return std::unique_ptr<TcpSocket>(new TcpSocket(static_cast<std::uintptr_t>(fd)));
}

int TcpSocket::Read(char* buffer, std::size_t size) {
    if (pImpl_->fd_ == -1) {
        return -1;
    }
    for (;;) {
        const ssize_t n = ::recv(pImpl_->fd_, buffer, size, 0);
        if (n != -1 || errno != EINTR) {
            return static_cast<int>(n);  // 0 = FIN, -1 = ошибка (errno)
        }
    }
}

bool TcpSocket::Write(const char* data, std::size_t size) {
    if (pImpl_->fd_ == -1) {
        return false;
    }
    // send может отправить меньше, чем просили, цикл досылки обязателен.
    // MSG_NOSIGNAL: не получать SIGPIPE при записи в закрытый пир.
    for (std::size_t sent = 0; sent < size;) {
        const ssize_t n = ::send(pImpl_->fd_, data + sent, size - sent, MSG_NOSIGNAL);
        if (n == -1) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        if (n == 0) {
            return false;  // страховка от вечного цикла (на blocking TCP не бывает)
        }
        sent += static_cast<std::size_t>(n);
    }
    return true;
}

void TcpSocket::Close() {
    if (pImpl_->fd_ != -1) {
        ::close(pImpl_->fd_);
        pImpl_->fd_ = -1;
        pImpl_->listening_.store(false);
    }
}

void TcpSocket::Interrupt() {
    // Linux: shutdown() на слушающем сокете будит заблокированный accept
    // (вернётся EINVAL). fd остаётся валидным закроет Close()/деструктор.
    // Приём Linux-специфичный (не POSIX-портируемый), но у нас Linux+Windows.
    if (pImpl_->fd_ != -1) {
        ::shutdown(pImpl_->fd_, SHUT_RDWR);
    }
}