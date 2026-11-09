#include "EmergencyPriorityQueue.h"
#include <iostream>
#include <climits>
EmergencyPriorityQueue::EmergencyPriorityQueue(int initialCapacity)
    : size(0), capacity(initialCapacity > 0 ? initialCapacity : 8) {
    requests = new EmergencyRequest[capacity];
}
EmergencyPriorityQueue::~EmergencyPriorityQueue() { delete[] requests; }
bool EmergencyPriorityQueue::higherPriority(const EmergencyRequest& a, const EmergencyRequest& b) const {
    if (a.priority != b.priority) { return a.priority > b.priority; }
    if (a.requestTime != b.requestTime) { return a.requestTime < b.requestTime; }
    return a.sequenceNumber < b.sequenceNumber;
}
bool EmergencyPriorityQueue::grow() {
    if (capacity > INT_MAX / 2) { return false; }
    int newCapacity = capacity * 2;
    EmergencyRequest* expanded = new EmergencyRequest[newCapacity];
    for (int i = 0; i < size; ++i) { expanded[i] = requests[i]; }
    delete[] requests;
    requests = expanded;
    capacity = newCapacity;
    return true;
}
// Heap adjustment: move an inserted child toward its correct parent.
void EmergencyPriorityQueue::siftUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (!higherPriority(requests[index], requests[parent])) { break; }
        EmergencyRequest temporary = requests[parent];
        requests[parent] = requests[index];
        requests[index] = temporary;
        index = parent;
    }
}
// Heap adjustment: replace the root with the stronger child until ordered.
void EmergencyPriorityQueue::siftDown(int index) {
    while (index < size / 2) {
        int child = index * 2 + 1;
        if (child + 1 < size && higherPriority(requests[child + 1], requests[child])) {
            ++child;
        }
        if (!higherPriority(requests[child], requests[index])) { break; }
        EmergencyRequest temporary = requests[index];
        requests[index] = requests[child];
        requests[child] = temporary;
        index = child;
    }
}
bool EmergencyPriorityQueue::insert(const EmergencyRequest& request) {
    if (request.vehicleId < 0 || request.priority <= 0 || request.requestTime < 0 || request.sequenceNumber < 0) {
        return false;
    }
    if (size == capacity && !grow()) { return false; }
    requests[size] = request;
    siftUp(size);
    ++size;
    return true;
}
bool EmergencyPriorityQueue::extractMax(EmergencyRequest& request) {
    if (isEmpty()) { return false; }
    request = requests[0];
    --size;
    if (size > 0) {
        requests[0] = requests[size];
        siftDown(0);
    }
    return true;
}
bool EmergencyPriorityQueue::peek(EmergencyRequest& request) const {
    if (isEmpty()) { return false; }
    request = requests[0];
    return true;
}
bool EmergencyPriorityQueue::isEmpty() const { return size == 0; }
int EmergencyPriorityQueue::getSize() const { return size; }
void EmergencyPriorityQueue::clear() { size = 0; }
void EmergencyPriorityQueue::display() const {
    std::cout << "Emergency heap (array order):\n";
    for (int i = 0; i < size; ++i) {
        std::cout << "ID=" << requests[i].vehicleId << " priority=" << requests[i].priority
                  << " time=" << requests[i].requestTime << " sequence=" << requests[i].sequenceNumber << '\n';
    }
}
