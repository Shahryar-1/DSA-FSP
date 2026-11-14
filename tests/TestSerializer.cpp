#include "../backend/StateSerializer.h"
#include "TestHelper.h"
#include <fstream>
#include <locale>
// Force a non-JSON decimal separator to verify serializer locale isolation.
struct CommaDecimal : std::numpunct<char> {
    char do_decimal_point() const override { return ','; }
};
int testSerializer() {
    TestResults t;
    TrafficManager m; Simulation s(m);
    std::string empty = StateSerializer::state(s);
    t.check(empty.find("\"vehicles\":[]") != std::string::npos
        && empty.find("\"tickets\":[]") != std::string::npos
        && empty.find("\"status\":\"STOPPED\"") != std::string::npos, "empty snapshot categories");
    t.check(StateSerializer::quote(std::string("\"\\\n\t\r\b\f") + char(0) + char(31))
        == "\"\\\"\\\\\\u000a\\u0009\\u000d\\u0008\\u000c\\u0000\\u001f\"", "escape quotes slashes and all control bytes");
    int id; m.addEmergencyVehicle(AMBULANCE, 0, 1, id);
    std::string queued = StateSerializer::state(s);
    t.check(queued.find("\"vehicleIds\":[1]") != std::string::npos
        && queued.find("\"frontVehicleId\":1") != std::string::npos
        && queued.find("\"status\":\"PENDING\"") != std::string::npos, "actual lane and emergency membership");
    s.step(); s.step();
    std::locale previous = std::locale::global(std::locale(std::locale::classic(), new CommaDecimal));
    std::string travelling = StateSerializer::state(s);
    std::locale::global(previous);
    t.check(travelling.find("\"roadProgress\":0.333333") != std::string::npos
        && travelling.find("\"currentRoad\":{\"from\":0,\"to\":1}") != std::string::npos
        && travelling.find("\"remainingTravelTicks\":2") != std::string::npos, "road position and locale-independent numbers");
    t.check(travelling.find("\"route\":[0,1]") != std::string::npos
        && travelling.find("\"currentTick\":2") != std::string::npos
        && travelling.find("\"simulationTick\":2") != std::string::npos, "route and coherent clock");
    t.check(StateSerializer::state(s) == travelling && m.getCurrentTick() == 2, "serialization does not mutate state");
    s.step(); s.step();
    std::string completed = StateSerializer::state(s);
    t.check(completed.find("\"status\":\"COMPLETED\"") != std::string::npos
        && completed.find("\"currentRoad\":null") != std::string::npos
        && completed.find("\"nextIntersection\":null") != std::string::npos, "completed has no current road");
    TrafficEngine isolated;
    for (int from = 0; from < 4; ++from) {
        for (int to = 0; to < 4; ++to) { isolated.removeRoad(from, to); }
    }
    t.check(StateSerializer::roads(isolated) == "[]"
        && StateSerializer::intersections(isolated).find("\"lanes\":[]") != std::string::npos, "empty road and lane arrays");
    TrafficEngine blocked(1);
    blocked.generateVehicle(NORMAL, 0, 3, id); blocked.runTicks(3);
    blocked.generateVehicle(NORMAL, 1, 3, id); blocked.stepSimulation();
    std::string blockedJson = StateSerializer::vehicles(blocked);
    t.check(blockedJson.find("\"status\":\"BLOCKED\"") != std::string::npos
        && blockedJson.find("\"roadProgress\":1") != std::string::npos, "blocked vehicle remains at road end");
    TrafficEngine arrivalOrder;
    arrivalOrder.generateVehicle(NORMAL, 0, 3, id);
    arrivalOrder.generateVehicle(NORMAL, 1, 0, id); arrivalOrder.runTicks(3);
    arrivalOrder.generateVehicle(NORMAL, 1, 3, id);
    arrivalOrder.generateVehicle(NORMAL, 1, 3, id); arrivalOrder.stepSimulation();
    std::string lanes = StateSerializer::intersections(arrivalOrder);
    t.check(lanes.find("\"frontVehicleId\":3,\"vehicleIds\":[1,3,4],\"orderedVehicleIds\":[3,4,1]") != std::string::npos,
        "three-member FIFO order exposed without changing legacy membership");
    t.check(StateSerializer::intersections(arrivalOrder) == lanes,
        "repeated snapshot for reload does not mutate lane order");
    int expected[] = {3, 4, 1};
    bool fifo = true;
    for (int i = 0; i < 3; ++i) {
        const Lane* lane = arrivalOrder.getIntersection(1)->getLaneTo(3);
        int front;
        if (!lane->peek(front) || front != expected[i]) { fifo = false; break; }
        int countBefore = lane->getLength();
        for (int tick = 0; tick < 50 && lane->getLength() == countBefore; ++tick) { arrivalOrder.stepSimulation(); }
        if (lane->getLength() != countBefore - 1) { fifo = false; }
    }
    t.check(fifo, "serialized FIFO matches actual subsequent departures");
    t.check(StateSerializer::intersections(arrivalOrder).find("\"orderedVehicleIds\":[]") != std::string::npos,
        "empty FIFO snapshot is an array");
    // Independent JSON parser checks these artifacts in TestHttp.ps1.
    std::ofstream fixture("build/serializer_snapshots.json");
    fixture << '[' << empty << ',' << queued << ',' << travelling << ',' << completed << ']';
    t.check(fixture.good(), "write independent parser fixture");
    return t.finish();
}
#ifndef TRAFFICMIND_BACKEND_TESTS
int main() { return testSerializer(); }
#endif
