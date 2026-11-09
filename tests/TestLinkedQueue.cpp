#include "../dsa/LinkedQueue.h"
#include "TestHelper.h"
int testLinkedQueue() {
    TestResults tests;
    LinkedQueue queue;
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
