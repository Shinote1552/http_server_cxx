#include "app/http_server.hpp"
#include <cstddef>
#include <utility>
#include "app/http_codec.hpp"

namespace {
    constexpr std::size_t kMaxHeadBytes = 8192;
}

HttpServer::HttpServer(std::unique_ptr<ISocket> listener,
                       std::unique_ptr<IRequestHandler> handler)
    : listener_(std::move(listener)), handler_(std::move(handler)) {
}

int HttpServer::Run() {
    running_ = true;
    while (running_) {
        auto client = listener_->Accept();
        if (!client) {
            if (!running_) break;  // Shutdown() разбудил accept через Interrupt()
            continue;
        }
        HandleClient(*client);  // пока последовательно: один клиент за раз
    }
    running_ = false;
    return 0;
}

void HttpServer::Shutdown() {
    running_ = false;
    listener_->Interrupt();
}

std::string HttpServer::ReadRequestHead(ISocket& client) {
    std::string head;
    char buf[4096];
    while (head.find("\r\n\r\n") == std::string::npos) {
        const int n = client.Read(buf, sizeof(buf));
        if (n <= 0) return {};
        head.append(buf, static_cast<std::size_t>(n));
        if (head.size() > kMaxHeadBytes) return {};
    }
    return head;
}

void HttpServer::HandleClient(ISocket& client) {
    const std::string head = ReadRequestHead(client);
    if (head.empty()) return;

    Request req;
    Response resp;
    if (!ParseRequestLine(head, req)) {
        resp = Response{HttpStatus::kHttp400, "400 Bad Request\n"};
    } else if (req.method != "GET") {
        resp = Response{HttpStatus::kHttp501, "501 Only GET is supported\n"};
    } else {
        resp = handler_->Handle(req);
    }

    const std::string raw = FormatResponse(resp);
    client.Write(raw.data(), raw.size());
    client.Close();
}
/*
OLD

class HttpServer {
public:
    HttpServer(std::unique_ptr<ISocket> listener,
               std::unique_ptr<IRequestHandler> handler);

    // Блокирует вызывающий поток. Возвращает 0 после штатного Shutdown().
    int Run();

    // Можно вызывать из другого потока.
    void Shutdown();

private:
    void HandleClient(ISocket& client);
    std::string ReadRequestHead(ISocket& client);

    std::unique_ptr<ISocket> listener_;
    std::unique_ptr<IRequestHandler> handler_;
    std::atomic<bool> running_{false};
};

*/