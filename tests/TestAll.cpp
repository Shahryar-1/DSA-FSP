#include <iostream>
int testLinkedQueue();
int testPriorityQueue();
int testMinHeap();
int testGraph();
int testSimulation();
int testExport();
int main() {
    int failures = 0;
    failures += testLinkedQueue();
    failures += testPriorityQueue();
    failures += testMinHeap();
    failures += testGraph();
    failures += testSimulation();
    failures += testExport();
    std::cout << "Complete suite: " << failures << " failed checks\n";
    return failures == 0 ? 0 : 1;
}
