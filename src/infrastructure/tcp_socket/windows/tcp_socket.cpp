#include <WinSock2.h>
#include <WS2tcpip.h>

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

#include "../tcp_socket.hpp"

// локальная видимость без обьявления static
namespace {
    struct WinsockInit {
        WinsockInit() {
            WSADATA wsaData;
            if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
                std::cerr << "WSAStartup failed\n";
                std::exit(1); // Временное решение т.к. throw на статической инициализации = terminate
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
    std::atomic<bool> listening_{false};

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
    addrinfo hints{};
    addrinfo *result = nullptr;
    hints.ai_family = AF_INET;        // использовать только IPv4
    hints.ai_socktype = SOCK_STREAM;  // потоковый сокет (TCP)
    hints.ai_protocol = IPPROTO_TCP;  // протокол TCP
    hints.ai_flags = AI_PASSIVE;      // готовим адрес для bind а не connect


    std::string portStr = std::to_string(port);

    const char* node = address.empty() ? nullptr : address.c_str();

    const int res = getaddrinfo(node, portStr.c_str(), &hints, &result);

    if (res != 0) {
        std::cerr << "getaddrinfo failed: " << res << std::endl;
        return false;
    }

    pImpl_->socket_ = socket(result->ai_family, result->ai_socktype, result->ai_protocol);

    if (pImpl_->socket_ == INVALID_SOCKET) {
        std::cerr << "socket failed: " << WSAGetLastError() << std::endl;
        freeaddrinfo(result);
        return false;
    }

    // SO_REUSEADDR на Windows позволяет "угнать" чужой порт, поэтому не ставим.

    int ok = SOCKET_ERROR;
    ok = bind(pImpl_->socket_, result->ai_addr, static_cast<int>(result->ai_addrlen));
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
    ok = SOCKET_ERROR;
    ok = ::listen(pImpl_->socket_, SOMAXCONN);
    if (ok == SOCKET_ERROR) {
        std::cerr << "listen failed: " << WSAGetLastError() << std::endl;
        closesocket(pImpl_->socket_);
        pImpl_->socket_ = INVALID_SOCKET;
        return false;
    }

    pImpl_->listening_.store(true);
    return true;
}

std::unique_ptr<ISocket> TcpSocket::Accept() {
    if (!pImpl_->listening_) {
        return nullptr;
    }

    sockaddr_in clientAddr {};
    int len = sizeof(clientAddr);
    // do while это плохая практика! нужно всегда for использовать для единообразия! Точно ли тут нужен цикл вообще?
    SOCKET clientSock = INVALID_SOCKET;
    for(;;){
        clientSock = ::accept(pImpl_->socket_, reinterpret_cast<sockaddr*>(&clientAddr), &len);
        if (clientSock != INVALID_SOCKET || WSAGetLastError() != WSAEINTR) {
            break;
        }
    }

    if (clientSock == INVALID_SOCKET) {
        return nullptr;
    }

    // Создаём новый объект TcpSocket через приватный конструктор
    return std::unique_ptr<TcpSocket>(
        new TcpSocket(static_cast<uintptr_t>(clientSock))
    );

    

}

int TcpSocket::Read(char* buffer, std::size_t size) {
    if (pImpl_->socket_ == INVALID_SOCKET) {
        return -1;
    }

    for (;;) {
        const int n = recv(pImpl_->socket_, buffer, static_cast<int>(size), 0);

        if (n != SOCKET_ERROR || WSAGetLastError() != WSAEINTR) {
            return n;  // 0 = FIN, SOCKET_ERROR(-1) = ошибка (WSAGetLastError)
        }
    }
}

bool TcpSocket::Write(const char* data, std::size_t size) {
    if (pImpl_->socket_ == INVALID_SOCKET) {
        return false;
    }

    const int total = static_cast<int>(size);
    for (int sent = 0; sent < total;) {
        const int n = send(pImpl_->socket_, data + sent, total - sent, 0);
        if (n == SOCKET_ERROR) {
            if (WSAGetLastError() == WSAEINTR) {
                continue;
            }
            return false;
        }
        if (n == 0) {
            return false;
        }
        sent += n;
    }
    return true;
}

// будит блокирующий accept из другого потока.(Временный компромис)
void TcpSocket::Interrupt() {
    Close();
}

void TcpSocket::Close() {
    if (pImpl_->socket_ != INVALID_SOCKET) {
        closesocket(pImpl_->socket_);
        pImpl_->socket_ = INVALID_SOCKET;
        pImpl_->listening_ = false;
    }
}