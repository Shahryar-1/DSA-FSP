#include "../engine/Lane.h"
#include "TestHelper.h"
int testLane() {
    TestResults tests;
    Lane lane;
    int id = 99;
    tests.check(!lane.addVehicle(1) && !lane.removeVehicle(id) && id == 99, "unconfigured lane rejects use");
    tests.check(!lane.initialize(0, 0, 0, 2) && !lane.initialize(0, 0, 1, 0), "invalid lane configuration");
    tests.check(lane.initialize(1, 0, 1, 2) && lane.isEmpty(), "configure real movement");
    tests.check(!lane.addVehicle(-1) && !lane.addVehicle(0), "invalid engine IDs rejected");
    tests.check(lane.addVehicle(1) && !lane.addVehicle(1) && lane.contains(1), "duplicate insertion rejected");
    tests.check(lane.addVehicle(2) && lane.isFull() && !lane.addVehicle(3), "full lane preserves queued vehicles");
    tests.check(lane.peek(id) && id == 1 && lane.getLength() == 2, "peek preserves FIFO and size");
    tests.check(lane.removeVehicle(id) && id == 1 && !lane.contains(1), "FIFO first removal");
    tests.check(lane.removeVehicle(id) && id == 2 && lane.isEmpty(), "FIFO final removal");
    tests.check(lane.addVehicle(3) && lane.peek(id) && id == 3, "reuse after emptying");
    lane.addWaitingTime(4);
    tests.check(lane.getTotalWaitingTime() == 4 && lane.getAverageWaitingTime() == 4.0, "waiting statistics use queued count");
    lane.clear();
    lane.clear();
    tests.check(lane.isEmpty() && lane.getTotalWaitingTime() == 0 && lane.getAverageWaitingTime() == 0.0, "clear safely resets statistics");
    tests.check(lane.addVehicle(4), "reuse after clear");
    return tests.finish();
}
#ifndef TRAFFICMIND_ENGINE_TESTS
int main() { return testLane(); }
#endif
