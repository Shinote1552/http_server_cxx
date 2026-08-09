#pragma once // HTTP_SERVER_H

#include <memory>
#include "./request_handler_interface.hpp"
#include "./socket_interface.hpp"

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