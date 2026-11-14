#ifndef TRAFFICMIND_API_SERVER_H
#define TRAFFICMIND_API_SERVER_H
#include "StateSerializer.h"
#include <string>
struct ApiResponse { int status; std::string body; };
class ApiServer {
private:
    TrafficManager manager;
    Simulation simulation;
    bool healthy;
    ApiResponse dispatch(const std::string& method, const std::string& path, const std::string& body);
public:
    explicit ApiServer(int laneCapacity = TrafficConfig::LaneCapacity);
    ApiServer(const ApiServer&) = delete;
    ApiServer& operator=(const ApiServer&) = delete;
    // Synchronous entry point shared by transport and integration tests.
    ApiResponse handleRequest(const std::string& method, const std::string& path, const std::string& body = "");
    // Windows loopback only. Ctrl+C stops the process. Returns false on startup/accept failure.
    bool run(int port = TrafficConfig::Port);
};
#endif
