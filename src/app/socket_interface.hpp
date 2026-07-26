#pragma once  // SOCKET_INTERFACE_H

#include <memory>
#include <span>
#include <string>

class ISocket {
public:
    virtual ~ISocket() = default;
    virtual bool Listen(const std::string& address, int port) = 0;
    virtual std::unique_ptr<ISocket> Accept() = 0;
    virtual int Read(std::span<char> buffer) = 0;
    virtual bool Write(std::span<const char> data) = 0;
    virtual void Close() = 0;
};