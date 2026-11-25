#ifndef TRAFFICMIND_SIMULATION_H
#define TRAFFICMIND_SIMULATION_H
#include "../dsa/RoadGraph.h"
#include "../dsa/LinkedQueue.h"
#include "../dsa/EmergencyPriorityQueue.h"

static const int MAX_VEHICLES = 2000;
static const int MAX_INCIDENTS = 32;
static const int MAX_DISPATCH_LOG = 64;

struct SimConfig {
    unsigned int seed;       // random seed (same seed = same demand)
    int startHour;           // clock hour at tick 0 (tick = 1 simulated second)
    int baseSpawnPerMille;   // new vehicles per 1000 ticks at 100% demand
    int releaseInterval;     // a green approach releases one vehicle every N ticks
    bool smartSignals;       // heap-based adaptive signals, otherwise fixed round-robin
    bool adaptiveRouting;    // normal vehicles re-run Dijkstra at every intersection
    bool emergencyPriority;  // emergency units: yielding traffic + green corridor
    int maxActiveEmergency;  // units that may be on the road at once
    SimConfig();
};

enum VehicleState { ON_ROAD, QUEUED };

struct Vehicle {
    bool active;
    int id;                    // unique, increasing
    VehicleType type;
    int origin;
    int destination;
    int routeNodes[MAX_NODES]; // remaining plan; routeNodes[routeIndex] is the node at the end of currentRoad
    int routeRoads[MAX_NODES]; // routeRoads[i] joins routeNodes[i] to routeNodes[i + 1]
    int routeLength;
    int routeIndex;
    int currentRoad;           // road being driven, or waiting at the end of; -1 before departure
    VehicleState state;
    int remaining;             // ticks left on the current road
    int totalOnRoad;           // ticks the current road takes
    int spawnTick;
    int requestTick;           // emergency units: when the call was made
    int queuedSince;
    int waitTicks;
};

struct Signal {
    int greenRoad;    // incoming road with the green light, -1 if none
    int ticksLeft;
    int greenSince;
    int preemptRoad;  // incoming road forced green for an emergency unit, -1 if none
    int preemptSlot;  // slot of that unit
};

struct Incident {
    bool active;
    int id;
    int roadId;
    int reverseRoadId; // -1 when the road is one-way
    int startTick;
    int endTick;       // -1 = until cleared manually
};

struct SimStats {
    int tick;
    int spawned, completed, dropped, unroutable, reroutes;
    long long totalTravelTicks;
    int emergencyRequested, emergencyDispatched, emergencyCompleted, emergencyUnserved;
    long long totalEmergencyResponseTicks; // call -> arrival (includes waiting for a free unit)
    long long totalEmergencyTravelTicks;   // departure -> arrival (time on the road only)
    int maxEmergencyResponseTicks;
    long long totalWaitTicks;
    int incidents;
    int peakVehicles;
};

class Simulation {
private:
    RoadGraph* graph;               // not owned
    SimConfig config;
    Vehicle* vehicles;              // fixed pool, slot index = lane-queue entry
    LinkedQueue* laneQueue;         // one FIFO queue per road: vehicles waiting at its end
    Signal* signals;                // one per intersection
    int* lastGreenTick;             // per road
    Incident incidents[MAX_INCIDENTS];
    EmergencyPriorityQueue emergencyQueue;
    SimStats stats;
    unsigned int rngState;
    int nextVehicleId, nextRequestId, nextSequence, nextIncidentId;
    int activeEmergency, activeVehicles, freeHint;
    int dispatchLog[MAX_DISPATCH_LOG];
    int dispatchLogCount;

    unsigned int nextRandom();
    int demandPercent(int hour) const;
    int findFreeSlot();
    bool isPriorityUnit(const Vehicle& v) const;
    void enterRoad(int slot, int roadId);
    int tryAdvance(int slot);       // 0 = departed, 1 = blocked, 2 = dropped
    void completeVehicle(int slot);
    void dropVehicle(int slot);
    void clearPreempts(int slot);
    void preemptAhead(int slot);
    void chooseGreen(int node);
    void spawnTraffic();
    void dispatchEmergencies();
    bool launchEmergency(const EmergencyRequest& request);
    void updateSignals();
    void moveVehicles();
    void releaseQueues();
    void expireIncidents();
    void accumulateStats();
public:
    Simulation(RoadGraph* roadGraph, const SimConfig& cfg);
    ~Simulation();
    Simulation(const Simulation&) = delete;
    Simulation& operator=(const Simulation&) = delete;

    void step();
    void run(int ticks);
    int spawnVehicle(int origin, int destination);               // manual injection, returns slot or -1
    int requestEmergency(VehicleType type, int node, int severity); // severity 1..5, returns request id
    int createIncident(int roadId, int durationTicks);            // closes the road (both ways); id or -1
    bool clearIncident(int incidentId);
    int reportAccident(int roadId, int durationTicks, int severity); // incident + ambulance + police

    int getTick() const;
    int getClockSeconds() const;
    const SimConfig& getConfig() const;
    const RoadGraph& getGraph() const;
    const SimStats& getStats() const;
    const Vehicle& getVehicle(int slot) const;
    const Signal& getSignal(int node) const;
    const Incident& getIncident(int index) const;
    int activeVehicleCount() const;
    int queuedVehicleCount() const;
    int pendingEmergencyCount() const;
    int laneQueueSize(int roadId) const;
    int getDispatchLog(int* out, int capacity) const;  // request ids in the order they were dispatched
    double averageTravelSeconds() const;
    double averageEmergencyResponseSeconds() const;
    double averageEmergencyTravelSeconds() const;
    double averageWaitSecondsPerVehicle() const;
    int topCongested(int k, int* roadIds, int* permille) const; // heap-based top-K, descending
    void printDashboard() const;
};
#endif
