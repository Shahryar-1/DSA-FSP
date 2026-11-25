#include "../dsa/MinHeap.h"
#include "TestHelper.h"
int testMinHeap() {
    TestResults tests;
    MinHeap heap(1);
    HeapItem item = {-1, -1};
    tests.check(heap.isEmpty() && !heap.pop(item) && !heap.peek(item) && item.key == -1 && item.id == -1, "empty heap preserves output");
    heap.push(5, 50);
    tests.check(heap.peek(item) && item.key == 5 && item.id == 50 && heap.getSize() == 1, "single item and peek");
    heap.push(2, 20); heap.push(9, 90); heap.push(2, 10); heap.push(-4, 40);
    tests.check(heap.getSize() == 5, "capacity grows from one");
    long long expectedKeys[] = {-4, 2, 2, 5, 9};
    int expectedIds[] = {40, 10, 20, 50, 90};
    bool ordered = true;
    for (int i = 0; i < 5; ++i) {
        if (!heap.pop(item) || item.key != expectedKeys[i] || item.id != expectedIds[i]) { ordered = false; }
    }
    tests.check(ordered, "pops by key, equal keys by smaller id, negative keys allowed");
    tests.check(heap.isEmpty(), "empty after popping everything");
    for (int i = 99; i >= 0; --i) { heap.push(i, i); }
    bool ascending = true;
    for (int i = 0; i < 100; ++i) { if (!heap.pop(item) || item.key != i) { ascending = false; } }
    tests.check(ascending, "100 reverse-ordered pushes come out ascending");
    heap.push(3, 3); heap.clear(); heap.clear();
    tests.check(heap.isEmpty() && heap.getSize() == 0, "clear and repeated clear");
    heap.push(7, 7);
    tests.check(heap.pop(item) && item.key == 7, "reuse after clear");
    MinHeap fallback(0);
    tests.check(fallback.push(1, 1), "nonpositive capacity uses default");
    MinHeap maxHeap;
    maxHeap.push(-10, 1); maxHeap.push(-30, 2); maxHeap.push(-20, 3);
    tests.check(maxHeap.pop(item) && item.id == 2, "negated keys turn it into a max-heap");
    return tests.finish();
}
#ifndef TRAFFICMIND_ALL_TESTS
int main() { return testMinHeap(); }
#endif
