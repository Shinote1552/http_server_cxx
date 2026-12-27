#pragma once // HTTP_SERVER_H

#include <atomic>
#include <memory>
#include <string>
#include "app/deps/request_handler_interface.hpp"
#include "app/deps/socket_interface.hpp"

class HttpServer {
public:
    HttpServer(std::unique_ptr<ISocket> listener,
               std::unique_ptr<IRequestHandler> handler);
    int Run();           // блокирует поток; 0 после штатного Shutdown()
    void Shutdown();     // можно из другого потока

private:
    void HandleClient(ISocket& client);
    std::string ReadRequestHead(ISocket& client);

    std::unique_ptr<ISocket> listener_;
    std::unique_ptr<IRequestHandler> handler_;
    std::atomic<bool> running_{false};
};

/*
OLD


class HttpServer {
public:
    HttpServer(std::unique_ptr<ISocket> socket, std::unique_ptr<IRequestHandler> handler);

    // Запускает сервер, блокирует поток. Возвращает 0 при успешном завершении (Shutdown)
    int Run();

    // Корректно останавливает сервер. Может вызываться из другого потока.
    void Shutdown();

private:
    void HandleClient(std::unique_ptr<ISocket> client);
    std::string ReadRequest(ISocket& client);
    Request ParseRequest(const std::string& raw);
    std::string FormatResponse(const Response& resp);

    std::unique_ptr<ISocket> socket_;
    std::unique_ptr<IRequestHandler> handler_;

    std::atomic<bool> running_{false};
};

*/