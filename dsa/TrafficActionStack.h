#ifndef TRAFFICMIND_TRAFFIC_ACTION_STACK_H
#define TRAFFICMIND_TRAFFIC_ACTION_STACK_H
#include "VehicleData.h"
// Stores history only; popping an action does not undo traffic operations.
class TrafficActionStack {
private:
    struct Node { TrafficAction action; Node* next; };
    Node* top; // Most recent action, or null when empty.
    int size;
public:
    TrafficActionStack();
    ~TrafficActionStack();
    TrafficActionStack(const TrafficActionStack&) = delete;
    TrafficActionStack& operator=(const TrafficActionStack&) = delete;
    bool push(const TrafficAction& action); // O(1)
    bool pop(TrafficAction& action); // O(1)
    bool peek(TrafficAction& action) const; // O(1)
    bool isEmpty() const;
    int getSize() const;
    void clear(); // O(n)
    void display() const; // O(n)
};
#endif
