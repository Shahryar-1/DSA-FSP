#include "../dsa/VehicleHashTable.h"
#include "TestHelper.h"
int testHashTable() {
    TestResults tests;
    VehicleHashTable table(3);
    VehicleData result = {99, NORMAL, 0, 0, 0, 0};
    tests.check(table.getSize() == 0 && !table.search(0, result) && result.vehicleId == 99, "empty search preserves output");
    tests.check(!table.insert({-1, NORMAL, 0, 0, 0, 0}) && !table.search(-1, result)
                && !table.remove(-1) && !table.update({-1, NORMAL, 0, 0, 0, 0}) && !table.contains(-1), "negative keys rejected");
    table.insert({0, NORMAL, 1, 5, 10, 2});
    table.insert({3, AMBULANCE, 2, 4, 11, 3});
    table.insert({6, FIRE_TRUCK, 3, 5, 12, 4});
    tests.check(table.getSize() == 3 && table.contains(0) && table.contains(3) && table.contains(6), "three colliding keys including zero");
    tests.check(table.search(3, result) && result.vehicleType == AMBULANCE && result.currentIntersectionId == 2
                && result.destinationIntersectionId == 4 && result.arrivalTime == 11 && result.waitingTime == 3, "retrieve complete record");
    tests.check(!table.insert({3, NORMAL, 0, 0, 0, 0}) && table.getSize() == 3, "reject duplicate ID");
    tests.check(table.update({3, AMBULANCE, 4, 5, 11, 8}) && table.search(3, result)
                && result.currentIntersectionId == 4 && result.waitingTime == 8, "update existing record");
    tests.check(!table.update({99, NORMAL, 0, 0, 0, 0}) && !table.remove(99), "missing update and removal");
    tests.check(table.remove(3) && !table.contains(3) && table.contains(0) && table.contains(6), "remove middle of chain");
    tests.check(table.remove(6) && table.contains(0), "remove chain head");
    tests.check(table.remove(0) && table.getSize() == 0, "remove final chain node");
    table.insert({9, NORMAL, 0, 1, 0, 0});
    table.insert({12, NORMAL, 0, 1, 0, 0});
    table.clear();
    table.clear();
    tests.check(table.getSize() == 0 && !table.contains(9), "clear collision chains twice");
    tests.check(table.insert({9, NORMAL, 0, 1, 0, 0}) && table.contains(9), "reuse after clear");
    VehicleHashTable fallback(0);
    tests.check(fallback.insert({1, NORMAL, 0, 1, 0, 0}), "invalid bucket count uses default");
    return tests.finish();
}
#ifndef TRAFFICMIND_ALL_TESTS
int main() { return testHashTable(); }
#endif
