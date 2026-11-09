#include "TrafficActionStack.h"
#include <iostream>
TrafficActionStack::TrafficActionStack() : top(nullptr), size(0) {}
TrafficActionStack::~TrafficActionStack() { clear(); }
// Insertion: prepend the newest record.
bool TrafficActionStack::push(const TrafficAction& action) {
    top = new Node{action, top};
    ++size;
    return true;
}
// Deletion: unlink and release exactly the former top node.
bool TrafficActionStack::pop(TrafficAction& action) {
    if (isEmpty()) { return false; }
    Node* removed = top;
    action = removed->action;
    top = top->next;
    delete removed;
    --size;
    return true;
}
bool TrafficActionStack::peek(TrafficAction& action) const {
    if (isEmpty()) { return false; }
    action = top->action;
    return true;
}
bool TrafficActionStack::isEmpty() const { return size == 0; }
int TrafficActionStack::getSize() const { return size; }
void TrafficActionStack::clear() {
    TrafficAction ignored;
    while (pop(ignored)) {}
}
void TrafficActionStack::display() const {
    std::cout << "Actions newest -> oldest:\n";
    for (Node* node = top; node != nullptr; node = node->next) {
        std::cout << "Action=" << node->action.actionId << " type=" << node->action.actionType
                  << " vehicle=" << node->action.vehicleId << " intersection=" << node->action.intersectionId
                  << " tick=" << node->action.simulationTime << '\n';
    }
}
