#include "../engine/TrafficEngine.h"
#include "TestHelper.h"
int testTrafficEngine() {
    TestResults tests;
    TrafficEngine engine;
    tests.check(engine.getTick() == 0 && engine.getGraph().getVertexCount() == 4 && engine.validateState(), "initialized four-intersection engine");
    int id = 99;
    tests.check(!engine.generateVehicle(NORMAL, -1, 3, id)
                && !engine.generateVehicle(NORMAL, 0, 4, id) && id == 99 && engine.getTotalGenerated() == 0, "invalid trips do not count or consume output ID");
    tests.check(engine.generateVehicle(NORMAL, 0, 1, id) && id == 1, "register first unique ID");
    tests.check(!engine.setRoad(0, 1, 1) && !engine.removeRoad(0, 1), "active trip routes protected against network edits");
    engine.stepSimulation();
    tests.check(engine.getVehicle(1)->getStatus() == TRAVELLING && engine.getVehicle(1)->getRemainingTravel() == 3, "departure tick preserves full road travel time");
    engine.stepSimulation();
    tests.check(engine.getVehicle(1)->getRemainingTravel() == 2 && engine.getCompletedCount() == 0, "one tick on road");
    engine.stepSimulation();
    tests.check(engine.getVehicle(1)->getRemainingTravel() == 1 && engine.getCompletedCount() == 0, "no early completion");
    engine.stepSimulation();
    tests.check(engine.getVehicle(1)->getStatus() == COMPLETED && engine.getCompletedCount() == 1, "cost-three road completes three ticks after departure");
    VehicleData data;
    tests.check(engine.getVehicleData(1, data) && data.currentIntersectionId == 1 && data.waitingTime == 0, "hash record synchronized on arrival");
    tests.check(engine.generateVehicle(NORMAL, 0, 3, id) && id == 2, "IDs not reused after completion");
    int vertex;
    tests.check(engine.getVehicle(2)->getRouteLength() == 3 && engine.getVehicle(2)->getRouteVertex(1, vertex)
                && vertex == 1, "Dijkstra assigns cost-seven route through intersection one");
    bool consistent = true;
    for (int tick = 0; tick < 40; ++tick) { engine.stepSimulation(); consistent = engine.validateState() && consistent; }
    tests.check(consistent && engine.getCompletedCount() == 2, "multi-road journey remains consistent at every tick");
    tests.check(!engine.runTicks(-1) && engine.runTicks(0), "run count validation");
    engine.reset();
    tests.check(engine.getTick() == 0 && engine.getTotalGenerated() == 0 && engine.getActionCount() == 0
                && engine.validateState() && !engine.getVehicleData(1, data), "reset clears clock, records, queues, metadata and history");
    tests.check(engine.generateVehicle(AMBULANCE, 2, 2, id) && id == 1 && engine.getCompletedCount() == 1
                && engine.getCount(WAITING) == 0 && engine.getEmergencyManager().getPendingCount() == 0, "reset ID policy and zero-road completed trip");
    TrafficEngine capacity(1);
    int first, second = 99;
    capacity.generateVehicle(NORMAL, 0, 1, first);
    tests.check(!capacity.generateVehicle(NORMAL, 0, 1, second) && second == 99 && capacity.getTotalGenerated() == 1, "full origin rejects creation without loss");
    capacity.stepSimulation();
    tests.check(capacity.generateVehicle(NORMAL, 0, 1, second) && second == 2, "rejected creation did not consume ID");
    TrafficEngine blocked(1);
    int arriving, resident;
    blocked.generateVehicle(NORMAL, 0, 3, arriving);
    blocked.runTicks(3);
    blocked.generateVehicle(NORMAL, 1, 3, resident);
    blocked.stepSimulation();
    tests.check(blocked.getVehicle(arriving)->getStatus() == BLOCKED
                && blocked.getVehicle(arriving)->getRoutePosition() == 0 && blocked.getCount(BLOCKED) == 1
                && blocked.validateState(), "full receiving lane keeps arrival at road end without advancing route");
    blocked.stepSimulation();
    tests.check(blocked.getVehicle(arriving)->getStatus() == WAITING
                && blocked.getVehicle(arriving)->getRoutePosition() == 1 && blocked.validateState(), "blocked arrival retries and cannot depart on same tick");
    blocked.runTicks(40);
    tests.check(blocked.getCompletedCount() == 2 && blocked.validateState(), "blocked vehicles eventually complete without duplication");
    TrafficEngine disconnected;
    disconnected.removeRoad(0, 1);
    disconnected.removeRoad(0, 2);
    tests.check(disconnected.getIntersection(0)->getLaneCount() == 0 && !disconnected.generateVehicle(NORMAL, 0, 3, id)
                && disconnected.getTotalGenerated() == 0 && disconnected.validateState(), "unreachable trip rejected and graph defines lanes");
    disconnected.reset();
    tests.check(disconnected.getGraph().hasRoad(0, 1) && disconnected.getIntersection(0)->getLaneCount() == 2, "reset restores default roads");
    TrafficEngine limit;
    bool unique = true;
    for (int i = 1; i <= MAX_SIMULATION_VEHICLES; ++i) {
        if (!limit.generateVehicle(NORMAL, 0, 0, id) || id != i) { unique = false; }
    }
    tests.check(unique && !limit.generateVehicle(NORMAL, 0, 0, id)
                && limit.getTotalGenerated() == MAX_SIMULATION_VEHICLES && limit.validateState(), "documented vehicle bound and unique IDs");
    tests.check(engine.getVehicle(0) == nullptr && engine.getIntersection(4) == nullptr, "invalid read-only lookups safe");
    return tests.finish();
}
#ifndef TRAFFICMIND_ENGINE_TESTS
int main() { return testTrafficEngine(); }
#endif
