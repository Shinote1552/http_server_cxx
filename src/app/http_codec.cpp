#include "app/http_codec.hpp"

bool ParseRequestLine(const std::string& head, Request& out) {
    const auto eol = head.find("\r\n");
    if (eol == std::string::npos) return false;
    const std::string line = head.substr(0, eol);

    const auto sp1 = line.find(' ');
    if (sp1 == std::string::npos) return false;
    const auto sp2 = line.find(' ', sp1 + 1);
    if (sp2 == std::string::npos) return false;
    if (line.find(' ', sp2 + 1) != std::string::npos) return false;

    const std::string method = line.substr(0, sp1);
    std::string target = line.substr(sp1 + 1, sp2 - sp1 - 1);
    const std::string version = line.substr(sp2 + 1);

    if (method.empty() || target.empty() || target[0] != '/') return false;
    if (version != "HTTP/1.1" && version != "HTTP/1.0") return false;

    const auto q = target.find('?');
    if (q != std::string::npos) target.erase(q);

    out.method = method;
    out.path = target;
    return true;
}

std::string FormatResponse(const Response& resp) {
    std::string out;
    out.reserve(resp.body.size() + 128);
    out += "HTTP/1.1 " + std::to_string(static_cast<int>(resp.code)) + " " +
           HttpStatusToString(resp.code) + "\r\n";
    out += "Content-Type: text/plain; charset=utf-8\r\n";
    out += "Content-Length: " + std::to_string(resp.body.size()) + "\r\n";
    out += "Connection: close\r\n";
    out += "\r\n";
    out += resp.body;
    return out;
}