#include "../dsa/LinkedQueue.h"
#include "TestHelper.h"
int testLinkedQueue() {
    TestResults tests;
    LinkedQueue queue;
    int copied[3] = {99, 99, 99}, length = 99;
    tests.check(queue.copyTo(nullptr, 0, length) && length == 0
        && !queue.copyTo(copied, -1, length), "empty snapshot and negative capacity");
    queue.enqueue(3); queue.enqueue(4); queue.enqueue(1);
    tests.check(!queue.copyTo(copied, 2, length) && length == 0 && copied[0] == 99
        && !queue.copyTo(nullptr, 3, length), "snapshot rejects insufficient or null storage without writes");
    tests.check(queue.copyTo(copied, 3, length) && length == 3 && copied[0] == 3
        && copied[1] == 4 && copied[2] == 1 && queue.getSize() == 3, "exact-capacity FIFO snapshot");
    int removed;
    tests.check(queue.dequeue(removed) && removed == 3 && queue.copyTo(copied, 3, length)
        && length == 2 && copied[0] == 4 && copied[1] == 1, "snapshot preserves dequeue order and updates after departure");
    queue.clear();
    int value = 99;
    tests.check(queue.isEmpty() && queue.getSize() == 0, "queue initially empty");
    tests.check(!queue.dequeue(value) && !queue.peek(value) && value == 99, "empty operations preserve output");
    queue.enqueue(10);
    tests.check(queue.peek(value) && value == 10 && queue.getSize() == 1, "single insertion and peek");
    queue.enqueue(20);
    queue.enqueue(30);
    tests.check(queue.dequeue(value) && value == 10, "FIFO first");
    tests.check(queue.dequeue(value) && value == 20, "FIFO second");
    tests.check(queue.dequeue(value) && value == 30 && queue.isEmpty(), "remove final node");
    queue.enqueue(40);
    tests.check(queue.dequeue(value) && value == 40, "reuse after empty");
    queue.enqueue(50);
    queue.enqueue(60);
    queue.clear();
    queue.clear();
    tests.check(queue.isEmpty() && queue.getSize() == 0, "clear populated queue twice");
    queue.enqueue(70);
    tests.check(queue.peek(value) && value == 70, "reuse after clear; destructor owns remaining node");
    return tests.finish();
}
#ifndef TRAFFICMIND_ALL_TESTS
int main() { return testLinkedQueue(); }
#endif
