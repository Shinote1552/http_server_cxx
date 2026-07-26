#pragma once // TCP_SOCKET_H

#include "../app/socket_interface.hpp"

class TcpSocket : public ISocket{
public:
    TcpSocket();
    explicit TcpSocket(uintptr_t nativeSocket);
    ~TcpSocket() override;

    // Запрет копирования
    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    bool Listen(const std::string& address, int port) override;
    std::unique_ptr<ISocket> Accept() override;
    int Read(std::span<char> buffer) override;
    bool Write(std::span<const char> data) override;
    void Close() override;

private:
    uintptr_t m_socket;      // Дескриптор сокета (SOCKET в Windows, int в Linux)
    bool m_isListening = false;
};