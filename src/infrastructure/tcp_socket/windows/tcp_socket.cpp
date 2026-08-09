#include <WS2tcpip.h>
#include <WinSock2.h>
#include <basetsd.h>
#include <minwinbase.h>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <span>
#include <string>

#include "../tcp_socket.hpp"

// локальная видимость без обьявления static
namespace {
    struct WinsockInit {
        WinsockInit() {
            WSADATA wsaData;
            if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
                std::cerr << "WSAStartup failed\n";
                // не уверен хорошее ли это решение
                std::exit(1);
            }
        };

        ~WinsockInit() {
            WSACleanup();
        };
    } winsockInit;  // создаётся до main, разрушается после

}  // namespace

struct TcpSocket::Impl {
    // SOCKET это буквально UINT_PTR лол
    // INVALID_SOCKET это макс граница числа unsigned __int64 (~0)
    SOCKET socket_ = INVALID_SOCKET;
    bool listening_ = false;

    ~Impl() {
        if (socket_ != INVALID_SOCKET) {
            closesocket(socket_);
        }
    };
};

TcpSocket::TcpSocket() : pImpl_(std::make_unique<Impl>()) {
}

TcpSocket::TcpSocket(uintptr_t nativeSocket)
    : pImpl_(std::make_unique<Impl>()) {
    pImpl_->socket_ = static_cast<SOCKET>(nativeSocket);
}

TcpSocket::~TcpSocket() = default;


// Для pImpl_(unique) достаточно move, без exchange
TcpSocket::TcpSocket(TcpSocket&& other) noexcept
    : pImpl_(std::move(other.pImpl_)) {
}

TcpSocket& TcpSocket::operator=(TcpSocket&& other) noexcept {
    if (this != &other) {
        pImpl_ = std::move(other.pImpl_);
    }
    return *this;
}

bool TcpSocket::Listen(const std::string& address, int port) {
    struct addrinfo hints, *result = nullptr;
    ZeroMemory(&hints, sizeof(hints));
    hints.ai_family = AF_INET;        // использовать только IPv4
    hints.ai_socktype = SOCK_STREAM;  // потоковый сокет (TCP)
    hints.ai_protocol = IPPROTO_TCP;  // протокол TCP
    hints.ai_flags = AI_PASSIVE;      // готовим адрес для bind а не connect
    std::string portStr = std::to_string(port);
    int res = 0;  // возможно другое zeroval стоит выбрать

    res = getaddrinfo(nullptr, portStr.c_str(), &hints, &result);

    if (res != 0) {
        // Нужно продумать систему логгирования!
        std::cerr << "getaddrinfo failed: " << res << std::endl;
        return false;
    }

    pImpl_->socket_ =
        socket(result->ai_family, result->ai_socktype, result->ai_protocol);

    if (pImpl_->socket_ == INVALID_SOCKET) {
        std::cerr << "socket failed: " << WSAGetLastError() << std::endl;
        freeaddrinfo(result);
        return false;
    }

    int ok = SOCKET_ERROR;
    ok = bind(
        pImpl_->socket_, result->ai_addr, static_cast<int>(result->ai_addrlen)
    );
    if (ok == SOCKET_ERROR) {
        std::cerr << "bind failed: " << WSAGetLastError() << std::endl;
        closesocket(pImpl_->socket_);
        pImpl_->socket_ = INVALID_SOCKET;
        freeaddrinfo(result);
        return false;
    }
    freeaddrinfo(result);

    // :: явно указывает на вызов из глоабльного пространства имен
    // это подсказка для компилятора чтобы он не думал что мы вызываем
    // рекурсивно метод нашего класса
    ok = ::listen(pImpl_->socket_, SOMAXCONN);
    if (ok == SOCKET_ERROR) {
        std::cerr << "listen failed: " << WSAGetLastError() << std::endl;
        closesocket(pImpl_->socket_);
        pImpl_->socket_ = INVALID_SOCKET;
        return false;
    }

    // опять таки нужен ли будет мютекс?
    pImpl_->listening_ = true;

    // вроде в http серверах какой порт кто слушает сами сервера не выводят
    std::cout << "Listening on port " << port << std::endl;
    return true;
}

std::unique_ptr<ISocket> TcpSocket::Accept() {
    if (!pImpl_->listening_) {
        return nullptr;
    }

    sockaddr_in clientAddr {};
    int len = sizeof(clientAddr);
    ZeroMemory(&clientAddr, len);

    SOCKET clientSock = ::accept(
        pImpl_->socket_, reinterpret_cast<sockaddr*>(&clientAddr), &len
    );
    if (clientSock == INVALID_SOCKET) {
        return nullptr;
    }

    // Создаём новый объект TcpSocket через приватный конструктор
    return std::unique_ptr<TcpSocket>(
        new TcpSocket(static_cast<uintptr_t>(clientSock))
    );

    

}

int TcpSocket::Read(std::span<char> buffer) {
    if (pImpl_->socket_ == INVALID_SOCKET) {
        return -1;
    }

    return recv(
        pImpl_->socket_, buffer.data(), static_cast<int>(buffer.size()), 0
    );
}

bool TcpSocket::Write(std::span<const char> data) {
    if (pImpl_->socket_ == INVALID_SOCKET) {
        return false;
    }
    int total = static_cast<int>(data.size());
    return send(pImpl_->socket_, data.data(), total, 0) == total;
}

void TcpSocket::Close() {
    if (pImpl_->socket_ != INVALID_SOCKET) {
        closesocket(pImpl_->socket_);
        pImpl_->socket_ = INVALID_SOCKET;
        pImpl_->listening_ =
            false;  // будет ли так корректно работать без mutex?
    }
}