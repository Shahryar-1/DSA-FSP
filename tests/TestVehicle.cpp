#include "../engine/Vehicle.h"
#include "TestHelper.h"
int testVehicle() {
    TestResults tests;
    Vehicle vehicle;
    int path[] = {0, 1, 3};
    tests.check(vehicle.initialize(1, 0, 3, path, 3, 0), "valid route metadata");
    tests.check(vehicle.getId() == 1 && vehicle.getOriginalStart() == 0 && vehicle.getRouteLength() == 3, "identity and origin");
    tests.check(!vehicle.initialize(2, 0, 4, path, 3, 0) && vehicle.getId() == 1, "invalid destination preserves previous model");
    int invalid[] = {0, 1, 0};
    tests.check(!vehicle.initialize(2, 0, 0, invalid, 3, 0)
                && !vehicle.initialize(0, 0, 3, path, 3, 0)
                && !vehicle.initialize(2, 0, 3, nullptr, 3, 0), "invalid ID, cyclic route and null route rejected");
    tests.check(!vehicle.beginRoad(3, 0) && !vehicle.beginRoad(0, 1), "cannot depart on creation tick or zero-time road");
    tests.check(vehicle.beginRoad(3, 1) && vehicle.getStatus() == TRAVELLING, "waiting to travelling");
    tests.check(!vehicle.advanceTravel(1) && vehicle.getRemainingTravel() == 3, "departure tick does not decrement travel");
    tests.check(vehicle.advanceTravel(2) && vehicle.getRemainingTravel() == 2
                && !vehicle.advanceTravel(2), "at most one road update per tick");
    vehicle.advanceTravel(3);
    vehicle.advanceTravel(4);
    tests.check(vehicle.getStatus() == BLOCKED && vehicle.getCurrentIntersection() == 0, "road-end waits for receiving lane acceptance");
    tests.check(vehicle.acceptArrival(4) && vehicle.getStatus() == WAITING
                && vehicle.getCurrentIntersection() == 1 && vehicle.getRoutePosition() == 1, "arrival advances route once");
    tests.check(!vehicle.acceptArrival(4) && !vehicle.beginRoad(4, 4), "no duplicate arrival or immediate second departure");
    vehicle.beginRoad(4, 5);
    for (int tick = 6; tick <= 9; ++tick) { vehicle.advanceTravel(tick); }
    tests.check(vehicle.acceptArrival(9) && vehicle.getStatus() == COMPLETED
                && vehicle.getCurrentIntersection() == 3 && vehicle.getNextIntersection() == -1, "completion only at destination");
    int same[] = {2};
    tests.check(vehicle.initialize(2, 2, 2, same, 1, 10) && vehicle.getStatus() == COMPLETED, "start equals destination completes immediately");
    int output = 99;
    tests.check(!vehicle.getRouteVertex(4, output) && output == 99, "route bounds preserve output");
    return tests.finish();
}
#ifndef TRAFFICMIND_ENGINE_TESTS
int main() { return testVehicle(); }
#endif
