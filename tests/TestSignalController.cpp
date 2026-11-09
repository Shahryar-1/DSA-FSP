#include "../engine/SignalController.h"
#include "TestHelper.h"
int testSignalController() {
    TestResults tests;
    SignalController signal;
    tests.check(signal.initialize(3) && signal.getState() == RED && signal.getGreenLane() == -1, "initial all-red");
    tests.check(SignalController::calculateGreenDuration(0) == 3
                && SignalController::calculateGreenDuration(1) == 5
                && SignalController::calculateGreenDuration(4) == 11
                && SignalController::calculateGreenDuration(128) == 12, "adaptive duration and bounds");
    int demands[] = {1, 1, 1};
    tests.check(!signal.update(nullptr, 3) && !signal.update(demands, 2)
                && !signal.update(demands, 3, 3), "invalid update rejected");
    signal.update(demands, 3);
    tests.check(signal.getGreenLane() == 0 && signal.getRemainingTicks() == 5, "first fair green grant");
    for (int i = 0; i < 4; ++i) { signal.update(demands, 3); }
    tests.check(signal.getState() == GREEN && signal.getRemainingTicks() == 1, "green duration counted in exact ticks");
    signal.update(demands, 3);
    tests.check(signal.getState() == YELLOW && signal.getRemainingTicks() == 2 && signal.getGreenLane() == -1, "green transitions to two yellow ticks");
    signal.update(demands, 3);
    tests.check(signal.getState() == YELLOW && signal.getRemainingTicks() == 1, "second yellow interval");
    signal.update(demands, 3);
    tests.check(signal.getState() == RED && signal.getRemainingTicks() == 1, "all-red clearance");
    signal.update(demands, 3);
    tests.check(signal.getGreenLane() == 1, "round robin advances after clearance");
    bool served[3] = {false, false, false};
    bool safe = true;
    for (int tick = 0; tick < 80; ++tick) {
        signal.update(demands, 3);
        int greens = 0;
        for (int lane = 0; lane < 3; ++lane) {
            if (signal.getLaneState(lane) == GREEN) { ++greens; served[lane] = true; }
        }
        if (greens > 1) { safe = false; }
    }
    tests.check(safe && served[0] && served[1] && served[2], "no conflicting greens and sustained-demand fairness");
    signal.initialize(3);
    signal.update(demands, 3);
    signal.update(demands, 3, 2);
    tests.check(signal.getState() == YELLOW && signal.getGreenLane() == -1, "emergency preemption begins with yellow");
    signal.update(demands, 3, 2);
    signal.update(demands, 3, 2);
    tests.check(signal.getState() == RED, "preemption respects clearance");
    signal.update(demands, 3, 2);
    tests.check(signal.getGreenLane() == 2 && signal.isEmergencyGreen(), "requested movement receives green");
    for (int i = 0; i < 20; ++i) { signal.update(demands, 3, 2); }
    tests.check(signal.getGreenLane() == 2, "green held for FIFO emergency passage");
    signal.update(demands, 3);
    tests.check(signal.getState() == YELLOW && !signal.isEmergencyGreen(), "release emergency through yellow");
    for (int i = 0; i < 3; ++i) { signal.update(demands, 3); }
    tests.check(signal.getGreenLane() == 0, "normal round robin restored");
    int empty[] = {0, 0, 0};
    signal.initialize(3);
    signal.update(empty, 3);
    tests.check(signal.getState() == RED && signal.getGreenLane() == -1, "empty intersection stays red");
    signal.initialize(0);
    tests.check(signal.update(nullptr, 0), "no-road intersection safe");
    return tests.finish();
}
#ifndef TRAFFICMIND_ENGINE_TESTS
int main() { return testSignalController(); }
#endif
