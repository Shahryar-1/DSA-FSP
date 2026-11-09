#include <iostream>
int testLinkedQueue();
int testPriorityQueue();
int testStack();
int testHashTable();
int testGraph();
int main() {
    int failures = 0;
    failures += testLinkedQueue();
    failures += testPriorityQueue();
    failures += testStack();
    failures += testHashTable();
    failures += testGraph();
    std::cout << "Complete suite: " << failures << " failed checks\n";
    return failures == 0 ? 0 : 1;
}
