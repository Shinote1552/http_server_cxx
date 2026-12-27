#pragma once  // REQUEST_H

#include <string>

struct Request {
    std::string method;
    std::string path;
};