#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include "ApiServer.h"
#include "JsonRequest.h"
#include <iostream>
#include <sstream>
#include <locale>
#include <chrono>
#include <exception>
namespace {
ApiResponse error(int status, const char* message) {
    return {status, "{\"error\":{\"message\":" + StateSerializer::quote(message) + "}}"};
}
bool isGetPath(const std::string& path) {
    return path == "/api/health" || path == "/api/state" || path == "/api/analytics"
        || path == "/api/intersections" || path == "/api/vehicles";
}
bool isPostPath(const std::string& path) {
    return path == "/api/vehicles" || path == "/api/emergency" || path == "/api/simulation/start"
        || path == "/api/simulation/pause" || path == "/api/simulation/resume"
        || path == "/api/simulation/stop" || path == "/api/simulation/reset"
        || path == "/api/simulation/step" || path == "/api/simulation/tick";
}
std::string lower(std::string text) {
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] >= 'A' && text[i] <= 'Z') { text[i] = static_cast<char>(text[i] + 'a' - 'A'); }
    }
    return text;
}
std::string trim(const std::string& text) {
    std::size_t begin = 0, end = text.size();
    while (begin < end && (text[begin] == ' ' || text[begin] == '\t')) { ++begin; }
    while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
    return text.substr(begin, end - begin);
}
struct Request {
    std::string method, path, origin, contentType, host;
    int length;
};
// Independently validate the complete, bounded header block before granting
// CORS, even if the framing parser stopped at an earlier unrelated error.
// Never trust the first Origin without checking for a later duplicate.
std::string responseOrigin(const std::string& bytes, std::size_t headerEnd) {
    if (headerEnd == std::string::npos || headerEnd > bytes.size()
        || headerEnd > TrafficConfig::MaxHeaderBytes + 2048) { return ""; }
    std::size_t cursor = bytes.find("\r\n");
    if (cursor == std::string::npos) { return ""; }
    cursor += 2;
    bool seen = false;
    std::string origin;
    while (cursor < headerEnd - 2) {
        std::size_t end = bytes.find("\r\n", cursor);
        if (end == std::string::npos || end >= headerEnd) { return ""; }
        std::string line = bytes.substr(cursor, end - cursor);
        std::size_t colon = line.find(':');
        if (colon == std::string::npos || colon == 0) { return ""; }
        std::string name = lower(line.substr(0, colon));
        for (std::size_t i = 0; i < name.size(); ++i) {
            char c = name[i];
            if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) { return ""; }
        }
        std::string value = trim(line.substr(colon + 1));
        for (std::size_t i = 0; i < value.size(); ++i) {
            unsigned char c = static_cast<unsigned char>(value[i]);
            if ((c < 32 && c != '\t') || c == 127) { return ""; }
        }
        if (name == "origin") {
            if (seen) { return ""; }
            seen = true; origin = value;
        }
        cursor = end + 2;
    }
    return origin == TrafficConfig::FrontendOrigin ? origin : "";
}
// Only Content-Length framing is accepted. Duplicate framing/security headers fail closed.
int parseHeaders(const std::string& text, Request& request, int port) {
    std::size_t lineEnd = text.find("\r\n");
    if (lineEnd == std::string::npos) { return 400; }
    std::string first = text.substr(0, lineEnd);
    std::size_t space = first.find(' '), second = first.find(' ', space == std::string::npos ? 0 : space + 1);
    if (space == std::string::npos || second == std::string::npos
        || first.substr(second + 1) != "HTTP/1.1") { return 400; }
    request.method = first.substr(0, space); request.path = first.substr(space + 1, second - space - 1);
    if (request.method.empty() || request.path.empty()) { return 400; }
    bool lengthSeen = false, hostSeen = false, originSeen = false, typeSeen = false;
    request.length = 0;
    std::size_t cursor = lineEnd + 2;
    while (cursor < text.size()) {
        lineEnd = text.find("\r\n", cursor);
        if (lineEnd == std::string::npos) { return 400; }
        if (lineEnd == cursor) { break; }
        std::string line = text.substr(cursor, lineEnd - cursor);
        cursor = lineEnd + 2;
        std::size_t colon = line.find(':');
        if (colon == std::string::npos || colon == 0) { return 400; }
        std::string name = lower(line.substr(0, colon));
        for (std::size_t i = 0; i < name.size(); ++i) {
            char c = name[i];
            if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) { return 400; }
        }
        std::string value = trim(line.substr(colon + 1));
        for (std::size_t i = 0; i < value.size(); ++i) {
            unsigned char c = static_cast<unsigned char>(value[i]);
            if ((c < 32 && c != '\t') || c == 127) { return 400; }
        }
        if (name == "transfer-encoding" || name == "expect") { return 400; }
        if (name == "content-length") {
            if (lengthSeen || value.empty()) { return 400; } lengthSeen = true;
            for (std::size_t i = 0; i < value.size(); ++i) {
                if (value[i] < '0' || value[i] > '9') { return 400; }
                int digit = value[i] - '0';
                if (request.length > (TrafficConfig::MaxBodyBytes - digit) / 10) { return 413; }
                request.length = request.length * 10 + digit;
            }
        } else if (name == "host") {
            if (hostSeen) { return 400; } hostSeen = true; request.host = lower(value);
        } else if (name == "origin") {
            if (originSeen) { return 400; } originSeen = true; request.origin = value;
        } else if (name == "content-type") {
            if (typeSeen) { return 400; } typeSeen = true; request.contentType = lower(value);
        }
    }
    std::ostringstream portText; portText.imbue(std::locale::classic()); portText << ':' << port;
    if (!hostSeen || (request.host != "127.0.0.1" + portText.str() && request.host != "localhost" + portText.str())) { return 400; }
    if (originSeen && request.origin != TrafficConfig::FrontendOrigin
        && request.origin != "http://127.0.0.1" + portText.str()
        && request.origin != "http://localhost" + portText.str()) { return 403; }
    if (request.method == "POST") {
        if (!lengthSeen) { return 411; }
        std::size_t semicolon = request.contentType.find(';');
        if (trim(request.contentType.substr(0, semicolon)) != "application/json") { return 415; }
    }
    if ((request.method == "GET" || request.method == "OPTIONS") && request.length != 0) { return 400; }
    return 200;
}
typedef std::chrono::steady_clock Clock;
bool ready(SOCKET socket, bool writing, Clock::time_point deadline) {
    long long remaining = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - Clock::now()).count();
    if (remaining <= 0) { return false; }
    timeval timeout;
    timeout.tv_sec = static_cast<long>(remaining / 1000);
    timeout.tv_usec = static_cast<long>((remaining % 1000) * 1000);
    fd_set set; FD_ZERO(&set); FD_SET(socket, &set);
    return select(0, writing ? nullptr : &set, writing ? &set : nullptr, nullptr, &timeout) > 0;
}
const char* reason(int status) {
    switch (status) {
        case 200: return "OK"; case 201: return "Created";
        case 400: return "Bad Request"; case 403: return "Forbidden";
        case 404: return "Not Found"; case 405: return "Method Not Allowed";
        case 408: return "Request Timeout"; case 409: return "Conflict";
        case 411: return "Length Required"; case 413: return "Payload Too Large";
        case 415: return "Unsupported Media Type"; case 431: return "Request Header Fields Too Large";
        case 503: return "Service Unavailable"; default: return "Internal Server Error";
    }
}
void sendResponse(SOCKET socket, const ApiResponse& response, const std::string& origin, const std::string& path) {
    std::ostringstream out; out.imbue(std::locale::classic());
    out << "HTTP/1.1 " << response.status << ' ' << reason(response.status)
        << "\r\nContent-Type: application/json; charset=utf-8\r\nContent-Length: " << response.body.size()
        << "\r\nConnection: close\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nVary: Origin\r\n";
    if (origin == TrafficConfig::FrontendOrigin) {
        out << "Access-Control-Allow-Origin: " << TrafficConfig::FrontendOrigin
            << "\r\nAccess-Control-Allow-Methods: GET, POST, OPTIONS\r\nAccess-Control-Allow-Headers: Content-Type\r\n";
    }
    if (response.status == 405) {
        out << "Allow: ";
        if (isGetPath(path)) { out << "GET, "; }
        if (isPostPath(path)) { out << "POST, "; }
        out << "OPTIONS\r\n";
    }
    out << "\r\n" << response.body;
    std::string bytes = out.str();
    Clock::time_point deadline = Clock::now() + std::chrono::milliseconds(TrafficConfig::RequestTimeoutMs);
    std::size_t sent = 0;
    while (sent < bytes.size() && ready(socket, true, deadline)) {
        int count = send(socket, bytes.data() + sent, static_cast<int>(bytes.size() - sent), 0);
        if (count <= 0) { break; }
        sent += static_cast<std::size_t>(count);
    }
}
void serveClient(SOCKET socket, ApiServer& server, int port) {
    Clock::time_point deadline = Clock::now() + std::chrono::milliseconds(TrafficConfig::RequestTimeoutMs);
    std::string bytes; char buffer[2048];
    std::size_t headerEnd = std::string::npos;
    Request request;
    int status = 200;
    while (true) {
        if (headerEnd != std::string::npos && bytes.size() >= headerEnd + static_cast<std::size_t>(request.length)) { break; }
        if (!ready(socket, false, deadline)) { status = 408; break; }
        int count = recv(socket, buffer, sizeof(buffer), 0);
        if (count <= 0) { status = 400; break; }
        bytes.append(buffer, static_cast<std::size_t>(count));
        if (headerEnd == std::string::npos) {
            std::size_t separator = bytes.find("\r\n\r\n");
            if (separator != std::string::npos) {
                headerEnd = separator + 4;
                if (headerEnd > TrafficConfig::MaxHeaderBytes) { status = 431; break; }
                status = parseHeaders(bytes.substr(0, headerEnd), request, port);
                if (status != 200) { break; }
            } else if (bytes.size() >= TrafficConfig::MaxHeaderBytes) { status = 431; break; }
        }
    }
    ApiResponse response;
    if (status != 200) { response = error(status, reason(status)); }
    else {
        response = server.handleRequest(request.method, request.path,
            bytes.substr(headerEnd, static_cast<std::size_t>(request.length)));
    }
    sendResponse(socket, response, responseOrigin(bytes, headerEnd), request.path);
    // An oversized request may leave unread bytes in Winsock. Half-close the
    // response and briefly drain input so close does not discard the error
    // response with a TCP reset. The deadline also bounds malicious clients.
    shutdown(socket, SD_SEND);
    Clock::time_point drainDeadline = Clock::now() + std::chrono::milliseconds(100);
    while (ready(socket, false, drainDeadline)) {
        if (recv(socket, buffer, sizeof(buffer), 0) <= 0) { break; }
    }
}
}
ApiServer::ApiServer(int laneCapacity) : manager(laneCapacity), simulation(manager), healthy(true) {}
ApiResponse ApiServer::dispatch(const std::string& method, const std::string& path, const std::string& body) {
    if (body.size() > TrafficConfig::MaxBodyBytes) { return error(413, "Request body exceeds 4096 bytes."); }
    if (!isGetPath(path) && !isPostPath(path)) { return error(404, "Unknown API endpoint."); }
    if (method == "OPTIONS") { return {200, "{\"ok\":true}"}; }
    if (!healthy) { return error(503, "Backend fault; restart the process before further commands."); }
    if (method == "GET" && isGetPath(path)) {
        if (!body.empty()) { return error(400, "GET must not contain a body."); }
        const TrafficEngine& engine = manager.getTrafficEngine();
        if (path == "/api/health") { return {200, "{\"status\":\"ok\",\"schemaVersion\":1}"}; }
        if (path == "/api/state") { return {200, StateSerializer::state(simulation)}; }
        if (path == "/api/analytics") { return {200, StateSerializer::analytics(engine)}; }
        if (path == "/api/intersections") { return {200, StateSerializer::intersections(engine)}; }
        return {200, StateSerializer::vehicles(engine)};
    }
    if (method != "POST" || !isPostPath(path)) { return error(405, "HTTP method is not supported for this endpoint."); }
    if (path == "/api/vehicles" || path == "/api/emergency") {
        VehicleCommand command;
        if (!JsonRequest(body).vehicle(command)) { return error(400, "Expected exactly type, source and destination with a supported type and integer endpoints."); }
        if (command.source < 0 || command.source >= NETWORK_SIZE || command.destination < 0
            || command.destination >= NETWORK_SIZE || (path == "/api/emergency" && command.type == NORMAL)) {
            return error(400, "Invalid intersection or emergency vehicle type.");
        }
        int id;
        bool accepted = path == "/api/emergency"
            ? manager.addEmergencyVehicle(command.type, command.source, command.destination, id)
            : manager.addVehicle(command.type, command.source, command.destination, id);
        if (!accepted) { return error(409, manager.getLastError()); }
        std::ostringstream out; out.imbue(std::locale::classic());
        out << "{\"vehicleId\":" << id << ",\"currentTick\":" << manager.getCurrentTick() << '}';
        return {201, out.str()};
    }
    if (!JsonRequest(body).emptyObject()) { return error(400, "Lifecycle commands accept an empty body or empty JSON object only."); }
    bool success = false;
    if (path == "/api/simulation/start") { success = simulation.start(); }
    else if (path == "/api/simulation/pause") { success = simulation.pause(); }
    else if (path == "/api/simulation/resume") { success = simulation.resume(); }
    else if (path == "/api/simulation/stop") { success = simulation.stop(); }
    else if (path == "/api/simulation/step") { success = simulation.step(); }
    else if (path == "/api/simulation/tick") { success = simulation.advance(); }
    else if (path == "/api/simulation/reset") { simulation.reset(); success = true; }
    if (!success) { return error(409, simulation.getLastError()); }
    return {200, StateSerializer::state(simulation)};
}
ApiResponse ApiServer::handleRequest(const std::string& method, const std::string& path, const std::string& body) {
    try { return dispatch(method, path, body); }
    catch (...) {
        // Engine allocations are not transactional. Never continue after an unexpected fault.
        healthy = false;
        return error(500, "Unexpected backend failure; restart required.");
    }
}
bool ApiServer::run(int port) {
    if (port < 1 || port > 65535) { return false; }
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) { std::cerr << "Winsock initialization failed.\n"; return false; }
    SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == INVALID_SOCKET) { WSACleanup(); return false; }
    BOOL exclusive = TRUE;
    setsockopt(listener, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&exclusive), sizeof(exclusive));
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<u_short>(port));
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(listener, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR
        || listen(listener, 8) == SOCKET_ERROR) {
        std::cerr << "Cannot bind local API port " << port << "; Winsock error " << WSAGetLastError() << '\n';
        closesocket(listener); WSACleanup(); return false;
    }
    std::cout << "TrafficMind API: http://127.0.0.1:" << port << " (Ctrl+C to stop)\n" << std::flush;
    bool success = true;
    while (healthy) {
        SOCKET client = accept(listener, nullptr, nullptr);
        if (client == INVALID_SOCKET) { success = false; break; }
        // Nonblocking sockets plus an absolute request deadline bound slow clients.
        u_long nonblocking = 1;
        if (ioctlsocket(client, FIONBIO, &nonblocking) == SOCKET_ERROR) { closesocket(client); continue; }
        try { serveClient(client, *this, port); }
        catch (...) { healthy = false; success = false; }
        closesocket(client);
    }
    closesocket(listener); WSACleanup();
    return success && healthy;
}
