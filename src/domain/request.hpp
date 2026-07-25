#pragma once  // REQUEST_H

#include <string>

struct Request {
    std::string method;
    std::string path;
    // обычные string могут быть не самым быстрым решением
};