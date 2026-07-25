#pragma once  // STATUS_H

#include <string>

// HTTP status codes as defined in RFC 7231, 5789, etc.
enum class HttpStatus : int {
    // 2xx Success
    kHttp200 = 200,
    kHttp201 = 201,
    kHttp204 = 204,

    // 3xx Redirection
    kHttp301 = 301,
    kHttp302 = 302,
    kHttp304 = 304,

    // 4xx Client Errors
    kHttp400 = 400,
    kHttp401 = 401,
    kHttp403 = 403,
    kHttp404 = 404,
    kHttp405 = 405,
    kHttp409 = 409,

    // 5xx Server Errors
    kHttp500 = 500,
    kHttp501 = 501,
    kHttp502 = 502,
    kHttp503 = 503
};

inline std::string HttpStatusToString(HttpStatus status) {
    switch (status) {
        case HttpStatus::kHttp200:
            return "OK";
        case HttpStatus::kHttp201:
            return "Created";
        case HttpStatus::kHttp204:
            return "No Content";
        case HttpStatus::kHttp301:
            return "Moved Permanently";
        case HttpStatus::kHttp302:
            return "Found";
        case HttpStatus::kHttp304:
            return "Not Modified";
        case HttpStatus::kHttp400:
            return "Bad Request";
        case HttpStatus::kHttp401:
            return "Unauthorized";
        case HttpStatus::kHttp403:
            return "Forbidden";
        case HttpStatus::kHttp404:
            return "Not Found";
        case HttpStatus::kHttp405:
            return "Method Not Allowed";
        case HttpStatus::kHttp409:
            return "Conflict";
        case HttpStatus::kHttp500:
            return "Internal Server Error";
        case HttpStatus::kHttp501:
            return "Not Implemented";
        case HttpStatus::kHttp502:
            return "Bad Gateway";
        case HttpStatus::kHttp503:
            return "Service Unavailable";
        default:
            return "Unknown Status";
    }
}