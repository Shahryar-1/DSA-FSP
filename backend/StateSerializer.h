#ifndef TRAFFICMIND_STATE_SERIALIZER_H
#define TRAFFICMIND_STATE_SERIALIZER_H
#include "Simulation.h"
#include "AnalyticsManager.h"
#include <string>
// Strings/streams are communication buffers only, never traffic storage.
class StateSerializer {
public:
    static std::string quote(const std::string& value);
    static std::string simulation(const Simulation& simulation);
    static std::string analytics(const TrafficEngine& engine);
    static std::string intersections(const TrafficEngine& engine);
    static std::string vehicles(const TrafficEngine& engine);
    static std::string roads(const TrafficEngine& engine);
    static std::string emergency(const TrafficEngine& engine);
    static std::string state(const Simulation& simulation);
};
#endif
