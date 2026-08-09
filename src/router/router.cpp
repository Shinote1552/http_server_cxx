#pragma once // ROUTER_H

#include "./router.hpp"
#include "./../domain/status.hpp"


Router::Router(size_t expected_routes) {
    routes_.reserve(expected_routes);
}


void Router::AddRoute(const std::string& path, std::unique_ptr<IRequestHandler> handler){
    routes_[path] = std::move(handler);
}

Response Router::Handle(const Request& req){
    auto it = routes_.find(req.path);
    if (it != routes_.end()){
        return it->second->Handle(req);
    }

    return Response{HttpStatus::kHttp404, HttpStatusToString(HttpStatus::kHttp404)};
}