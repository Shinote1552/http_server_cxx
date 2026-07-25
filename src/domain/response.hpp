#pragma once  // RESPONSE_H

#include <string>

#include "status.hpp"

struct Response {
    HttpStatus code = HttpStatus::kHttp200;
    std::string body;
};