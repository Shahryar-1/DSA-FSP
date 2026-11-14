#ifndef TRAFFICMIND_TRAFFIC_MANAGER_H
#define TRAFFICMIND_TRAFFIC_MANAGER_H
#include "../engine/TrafficEngine.h"
#include "../config/TrafficConfig.h"
class TrafficManager {
private:
    TrafficEngine engine;
    const char* lastError;
public:
    explicit TrafficManager(int capacity = TrafficConfig::LaneCapacity);
    TrafficManager(const TrafficManager&) = delete;
    TrafficManager& operator=(const TrafficManager&) = delete;
    void initializeNetwork(); // Explicitly resets to engine defaults.
    bool addVehicle(VehicleType type, int source, int destination, int& id);
    bool addEmergencyVehicle(VehicleType type, int source, int destination, int& id);
    bool step();
    void reset();
    const Vehicle* getVehicleInformation(int id) const;
    bool getVehicleData(int id, VehicleData& data) const;
    const Intersection* getIntersectionInformation(int id) const;
    const TrafficEngine& getTrafficEngine() const;
    int getCurrentTick() const;
    const char* getLastError() const;
};
#endif
