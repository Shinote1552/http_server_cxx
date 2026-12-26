#pragma once // ROUTER_H

#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include "../app/deps/request_handler_interface.hpp"


// Роуты регистрируются ДО Run(); запись во время работы не потокобезопасна.
class Router : public IRequestHandler {
public:
    explicit Router(std::size_t expectedRoutes = kMapSize_);
    void AddRoute(const std::string& path,
                  std::unique_ptr<IRequestHandler> handler);
    Response Handle(const Request& req) override;

private:
    static constexpr std::size_t kMapSize_ = 256;
    std::unordered_map<std::string, std::unique_ptr<IRequestHandler>> routes_;
};