#include "Scenario.h"
#include "MapLoader.h"

ScenarioSpec::ScenarioSpec() : warmupTicks(300), totalTicks(900), emergencies(false), accident(false) {}

ScenarioResult runScenario(const ScenarioSpec& spec) {
    ScenarioResult result = ScenarioResult();
    RoadGraph* graph = buildSampleCity();
    if (graph == nullptr) { return result; }
    {
        Simulation sim(graph, spec.config);
        sim.run(spec.warmupTicks);
        if (spec.accident) {
            int road = graph->findRoad(6, 7); // Civil Hospital -> Court Chowk
            sim.reportAccident(road, 300, 4);
        }
        if (spec.emergencies) {
            sim.requestEmergency(AMBULANCE, 19, 5);   // critical, far corner
            sim.requestEmergency(POLICE_CAR, 14, 2);  // minor
            sim.requestEmergency(FIRE_TRUCK, 9, 3);   // serious
            sim.requestEmergency(AMBULANCE, 15, 4);   // very serious
        }
        sim.run(spec.totalTicks - spec.warmupTicks);
        const SimStats& st = sim.getStats();
        result.spawned = st.spawned; result.completed = st.completed; result.dropped = st.dropped;
        result.reroutes = st.reroutes;
        result.avgTripSeconds = sim.averageTravelSeconds();
        result.avgWaitPerVehicle = sim.averageWaitSecondsPerVehicle();
        result.emergencyRequested = st.emergencyRequested;
        result.emergencyCompleted = st.emergencyCompleted;
        result.emergencyUnserved = st.emergencyUnserved;
        result.avgEmergencyResponse = sim.averageEmergencyResponseSeconds();
        result.avgEmergencyTravel = sim.averageEmergencyTravelSeconds();
        result.worstEmergencyResponse = st.maxEmergencyResponseTicks;
        result.dispatchCount = sim.getDispatchLog(result.dispatchOrder, 16);
    }
    delete graph;
    return result;
}
