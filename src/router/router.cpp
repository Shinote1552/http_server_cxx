#include "./router.hpp"
#include "./../domain/status.hpp"

#include <utility>

Router::Router(std::size_t expectedRoutes) {
    routes_.reserve(expectedRoutes);
}

void Router::AddRoute(const std::string& path,
                      std::unique_ptr<IRequestHandler> handler) {
    routes_[path] = std::move(handler);
}

Response Router::Handle(const Request& req) {
    const auto it = routes_.find(req.path);
    if (it != routes_.end()) {
        return it->second->Handle(req);
    }
    return Response{HttpStatus::kHttp404, "404 Not Found\n"};
}