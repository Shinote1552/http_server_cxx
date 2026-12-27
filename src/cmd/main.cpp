

// src/cmd/main.cpp
#include <csignal>
#include <functional>
#include <iostream>
#include <memory>
#include <thread>
#include <utility>

#include "app/http_server.hpp"
#include "infrastructure/signal_waiter/signal_waiter.hpp"
#include "infrastructure/tcp_socket/tcp_socket.hpp"
#include "router/router.hpp"

namespace {
    class LambdaHandler : public IRequestHandler {
    public:
        explicit LambdaHandler(std::function<Response(const Request&)> fn)
            : fn_(std::move(fn)) {
        }
        Response Handle(const Request& req) override { return fn_(req); }

    private:
        std::function<Response(const Request&)> fn_;
    };
}

int main() {
    try {
        // До создания любых потоков (Linux: маска сигналов наследуется).
        SignalWaiter signals{SIGINT, SIGTERM};

        auto listener = std::make_unique<TcpSocket>();
        if (!listener->Listen("127.0.0.1", 8080)) {
            std::cerr << "Failed to start listening\n";
            return 1;
        }

        auto router = std::make_unique<Router>();
        router->AddRoute("/", std::make_unique<LambdaHandler>([](const Request&) {
            return Response{HttpStatus::kHttp200, "Hello from my C++17 server!\n"};
        }));
        router->AddRoute("/health", std::make_unique<LambdaHandler>([](const Request&) {
            return Response{HttpStatus::kHttp200, "ok\n"};
        }));

        HttpServer server(std::move(listener), std::move(router));

        std::thread signalThread([&] {
            signals.Wait();
            server.Shutdown();
        });

        std::cout << "Listening on http://127.0.0.1:8080 (Ctrl+C to stop)\n";
        const int rc = server.Run();
        signalThread.join();
        std::cout << "Stopped gracefully\n";
        return rc;
    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << "\n";
        return 1;
    }
}





// OLD

// #include <iostream>
// #include <memory>
// #include <vector>
// #include "../app/socket_interface.hpp"
// #include "../infrastructure/tcp_socket.hpp"

// int main() {
//     try {
//         auto server_socket = std::make_unique<TcpSocket>();
//         if (!server_socket->Listen("0.0.0.0", 8080)) {
//             std::cerr << "Failed to start listening\n";
//             return 1;
//         }

//         std::cout << "Waiting for connection...\n";
//         auto client = server_socket->Accept();
//         if (!client) {
//             std::cerr << "Accept failed\n";
//             return 1;
//         }

//         // Читаем запрос (в реальном сервере нужно читать до \r\n\r\n)
//         char buf[4096];
//         int bytes = client->Read(std::span<char>(buf, sizeof(buf)));
//         if (bytes > 0) {
//             std::string request(buf, bytes);
//             std::cout << "Received request:\n" << request << std::endl;
//         }

//         // Формируем HTTP-ответ
//         std::string body = "<html><body><h1>Hello from TcpSocket test!</h1></body></html>";
//         std::string response =
//             "HTTP/1.1 200 OK\r\n"
//             "Content-Type: text/html\r\n"
//             "Content-Length: " + std::to_string(body.size()) + "\r\n"
//             "Connection: close\r\n"
//             "\r\n" +
//             body;

//         if (client->Write(std::span<const char>(response.data(), response.size()))) {
//             std::cout << "Response sent successfully\n";
//         } else {
//             std::cerr << "Failed to send response\n";
//         }

//         client->Close();
//         server_socket->Close();
//     } catch (const std::exception& e) {
//         std::cerr << "Exception: " << e.what() << std::endl;
//         return 1;
//     }
//     return 0;
// }