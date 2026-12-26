#pragma once // TCP_SOCKET_H

#include <memory>
#include "../../app/deps/socket_interface.hpp"

class TcpSocket : public ISocket{
public:
    TcpSocket();
    ~TcpSocket() override;

    // Запрет копирования - Сокет уникальный ресурс
    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    // Не уверен на счет перемещения, нужно ли разрешать?
    // Наверное да но только через unique_ptr<ISocket>
    TcpSocket(TcpSocket&&) noexcept;
    TcpSocket& operator=(TcpSocket&&) noexcept;

    bool Listen(const std::string& address, int port) override;
    std::unique_ptr<ISocket> Accept() override;
    int Read(char* buffer, std::size_t size) override;
    bool Write(const char* data, std::size_t size) override;
    void Interrupt() override;
    void Close() override;

private:


// Изначально была простая идея,
// но такое решение тяжелее было бы в будущем поддерживать

/*
в Windows SOCKET - это UINT_PTR (указатель на структуру),
а в Linux сокет - это int. Мы не хотим включать <winsock2.h> 
в заголовочный файл (это нарушило бы переносимость и потянуло бы
множество системных зависимостей). Поэтому мы храним дескриптор
как uintptr_t, а в конкретных .cpp-файлах приводим к нужному типу
(static_cast<SOCKET>(m_socket) на Windows, static_cast<int>(m_socket) на Linux).

Храним дескриптор как uintptr_t, чтобы не включать системные заголовки.
Гарантируется, что SOCKET (Windows UINT_PTR) и int (Linux) помещаются в uintptr_t.
*/
// uintptr_t m_socket;      // Дескриптор сокета (SOCKET в Windows, int в Linux)
// bool m_isListening = false;


// SOCKET (Windows, UINT_PTR) и int (Linux) помещаются в uintptr_t.
// Системные заголовки живут только в .cpp (PIMPL).
explicit TcpSocket(std::uintptr_t nativeHandle);
struct Impl;

std::unique_ptr<Impl> pImpl_;

};