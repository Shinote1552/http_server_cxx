#pragma once // HTTP_CODEC
#include <string>
#include "domain/request.hpp"
#include "domain/response.hpp"

// Чистые функции: строка -> структура и структура -> строка. Без сокетов.
bool ParseRequestLine(const std::string& head, Request& out);
std::string FormatResponse(const Response& resp);