#ifndef TRAFFICMIND_TRAFFIC_CONFIG_H
#define TRAFFICMIND_TRAFFIC_CONFIG_H
namespace TrafficConfig {
    const int Port = 8080;
    const int LaneCapacity = 10;
    const int TickDurationMs = 1000; // Logical duration, not an OS timer.
    const int MaxRunTicks = 1000;
    const int MaxBodyBytes = 4096;
    const int MaxHeaderBytes = 8192;
    const int RequestTimeoutMs = 3000;
    const char FrontendOrigin[] = "http://127.0.0.1:5500";
}
#endif
