#include "../dsa/EmergencyPriorityQueue.h"
#include "TestHelper.h"
int testPriorityQueue() {
    TestResults tests;
    EmergencyPriorityQueue heap(1);
    EmergencyRequest result = {99, 1, 0, 0};
    tests.check(heap.isEmpty() && !heap.peek(result) && !heap.extractMax(result) && result.vehicleId == 99, "empty heap preserves output");
    tests.check(!heap.insert({-1, 3, 0, 0}) && !heap.insert({1, 0, 0, 0}) && !heap.insert({1, 1, -1, 0}) && !heap.insert({1, 1, 0, -1}), "reject invalid request fields");
    heap.insert({1, 1, 0, 0});
    tests.check(heap.peek(result) && result.vehicleId == 1 && heap.getSize() == 1, "single request");
    heap.insert({2, 3, 10, 2});
    heap.insert({3, 2, 0, 0});
    heap.insert({4, 3, 5, 3});
    heap.insert({5, 3, 5, 1});
    tests.check(heap.getSize() == 5, "capacity expands from one");
    int expected[] = {5, 4, 2, 3, 1};
    for (int i = 0; i < 5; ++i) {
        tests.check(heap.extractMax(result) && result.vehicleId == expected[i], "priority, time and sequence extraction order");
    }
    tests.check(heap.isEmpty(), "last extraction empties heap");
    heap.insert({6, 2, 1, 0});
    heap.clear();
    heap.clear();
    tests.check(heap.isEmpty() && heap.getSize() == 0, "clear and repeated clear");
    heap.insert({7, 3, 0, 0});
    tests.check(heap.extractMax(result) && result.vehicleId == 7, "reuse after clear");
    EmergencyPriorityQueue fallback(0);
    tests.check(fallback.insert({8, 1, 0, 0}), "nonpositive initial capacity uses default");
    for (int i = 0; i < 100; ++i) { heap.insert({i, i + 1, 0, i}); }
    bool ordered = true;
    for (int i = 99; i >= 0; --i) {
        if (!heap.extractMax(result) || result.vehicleId != i) { ordered = false; }
    }
    tests.check(ordered, "100 insertions and extractions exercise both heap adjustments");
    return tests.finish();
}
#ifndef TRAFFICMIND_ALL_TESTS
int main() { return testPriorityQueue(); }
#endif
