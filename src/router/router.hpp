#pragma once // ROUTER_H

#include <memory>
#include <string>
#include "absl/container/flat_hash_map.h" 
#include "../app/deps/request_handler_interface.hpp"

class Router : public IRequestHandler{
    public:
    explicit Router(size_t expected_routes = kMapSize_);

    void AddRoute(const std::string& path, std::unique_ptr<IRequestHandler> handler);
    Response Handle(const Request& req) override;

    private:
    static constexpr size_t kMapSize_ = 256;
    absl::flat_hash_map<std::string, std::unique_ptr<IRequestHandler>> routes_;
};