#ifndef TRAFFICMIND_TRAFFIC_ENGINE_H
#define TRAFFICMIND_TRAFFIC_ENGINE_H
#include "Vehicle.h"
#include "Intersection.h"
#include "EmergencyManager.h"
#include "../dsa/VehicleHashTable.h"
#include "../dsa/TrafficActionStack.h"
// Owns simulation state. Arrays store route/timer metadata, never replacement
// lane queues, request heaps, vehicle record tables or road graphs.
class TrafficEngine {
private:
    RoadGraph graph;
    VehicleHashTable records; // Authoritative shared VehicleData fields.
    Vehicle vehicles[MAX_SIMULATION_VEHICLES]; // Engine-only route/status slots, ID-1.
    Intersection intersections[NETWORK_SIZE];
    EmergencyManager emergencies;
    TrafficActionStack history;
    int laneCapacity;
    int tick;
    int generated;
    int completed;
    int nextActionId;
    const char* lastError;
    void initializeIntersections();
    void recordAction(ActionType type, int vehicleId, int intersection);
    void advanceRoadsAndArrivals();
    void registerWaitingEmergencies();
    void updateSignals();
    void processDepartures();
    void refreshWaitingStatistics(bool increaseWaiting);
public:
    explicit TrafficEngine(int configuredLaneCapacity = 10);
    TrafficEngine(const TrafficEngine&) = delete;
    TrafficEngine& operator=(const TrafficEngine&) = delete;
    void reset(); // Clears all traffic, resets IDs/tick, restores the default network.
    bool generateVehicle(VehicleType type, int start, int destination, int& vehicleId);
    bool stepSimulation();
    bool runTicks(int count);
    // Network edits are allowed only before the first successful generation.
    bool setRoad(int from, int to, int travelTicks, bool bidirectional = false);
    bool removeRoad(int from, int to, bool bidirectional = false);
    int getTick() const;
    int getTotalGenerated() const;
    int getCompletedCount() const;
    int getCount(VehicleStatus status) const;
    const Vehicle* getVehicle(int vehicleId) const;
    bool getVehicleData(int vehicleId, VehicleData& data) const;
    const Intersection* getIntersection(int id) const;
    const RoadGraph& getGraph() const;
    const EmergencyManager& getEmergencyManager() const;
    bool getLatestAction(TrafficAction& action) const;
    int getActionCount() const;
    const char* getLastError() const;
    bool validateState() const; // Diagnostic: verifies counters, membership and route state.
};
#endif
