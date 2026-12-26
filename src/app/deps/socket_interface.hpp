#pragma once  // SOCKET_I_H

#include <memory>
#include <string>

class ISocket {
public:
    virtual ~ISocket() = default;
    virtual bool Listen(const std::string& address, int port) = 0;
    virtual std::unique_ptr<ISocket> Accept() = 0;
    // ">0" прочитанные байты; "0" пир закрыл соединение (FIN); "-1" ошибка.
    virtual int Read(char* buffer, std::size_t size) = 0;
    // Записывает ВСЕ байты (цикл досылки) или возвращает false.
    virtual bool Write(const char* data, std::size_t size) = 0;
    // Будит заблокированный Accept() из другого потока: Accept вернёт nullptr.
    virtual void Interrupt() = 0;
    virtual void Close() = 0;
};
