#pragma once // REQUEST_HANDLER_I_H

#include "../domain/request.hpp"
#include "../domain/response.hpp"

class IRequestHandler {
public:
    virtual ~IRequestHandler() = default;

    // Обрабатывает HTTP-запрос и возвращает ответ. 
    // Ошибки кодируются в Response.statusCode.
    virtual Response Handle(const Request& request) = 0;
};