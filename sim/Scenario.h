#ifndef TRAFFICMIND_SCENARIO_H
#define TRAFFICMIND_SCENARIO_H
#include "Simulation.h"
// A scripted run on the built-in city, used by the demos and the tests so that
// two configurations can be compared on identical demand.
struct ScenarioSpec {
    SimConfig config;
    int warmupTicks;       // traffic builds up before anything is scripted
    int totalTicks;        // total length including the warm-up
    bool emergencies;      // at the end of warm-up: four calls of different severity
    bool accident;         // at the end of warm-up: a main road is closed for 300 ticks
    ScenarioSpec();
};
struct ScenarioResult {
    int spawned, completed, dropped, reroutes;
    double avgTripSeconds;
    double avgWaitPerVehicle;
    int emergencyRequested, emergencyCompleted, emergencyUnserved;
    double avgEmergencyResponse;   // call -> arrival
    double avgEmergencyTravel;     // on the road only
    int worstEmergencyResponse;
    int dispatchOrder[16];
    int dispatchCount;
};
ScenarioResult runScenario(const ScenarioSpec& spec);
#endif
