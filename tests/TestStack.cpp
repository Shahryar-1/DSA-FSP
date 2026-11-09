#include "../dsa/TrafficActionStack.h"
#include "TestHelper.h"
int testStack() {
    TestResults tests;
    TrafficActionStack stack;
    TrafficAction result = {99, SIGNAL_EVENT, 0, 0, 0};
    tests.check(stack.isEmpty() && stack.getSize() == 0, "stack initially empty");
    tests.check(!stack.pop(result) && !stack.peek(result) && result.actionId == 99, "empty operations preserve output");
    stack.push({1, VEHICLE_GENERATED, 101, 0, 0});
    stack.push({2, EMERGENCY_REGISTERED, 102, 1, 1});
    stack.push({3, ROAD_UPDATED, 0, 2, 2});
    tests.check(stack.getSize() == 3 && stack.peek(result) && result.actionId == 3, "peek newest action without removing");
    for (int expected = 3; expected >= 1; --expected) {
        tests.check(stack.pop(result) && result.actionId == expected, "LIFO action order");
    }
    tests.check(stack.isEmpty() && stack.getSize() == 0, "pop final action");
    stack.push({4, SIGNAL_EVENT, 0, 1, 4});
    tests.check(stack.pop(result) && result.actionId == 4, "reuse emptied stack");
    stack.push({5, SIGNAL_EVENT, 0, 1, 5});
    stack.push({6, SIGNAL_EVENT, 0, 1, 6});
    stack.clear();
    stack.clear();
    tests.check(stack.isEmpty(), "clear populated stack twice");
    stack.push({7, SIGNAL_EVENT, 0, 1, 7});
    tests.check(stack.peek(result) && result.actionId == 7, "reuse after clear; destructor frees node");
    return tests.finish();
}
#ifndef TRAFFICMIND_ALL_TESTS
int main() { return testStack(); }
#endif
