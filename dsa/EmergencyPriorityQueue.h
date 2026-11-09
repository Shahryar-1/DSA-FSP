#ifndef TRAFFICMIND_EMERGENCY_PRIORITY_QUEUE_H
#define TRAFFICMIND_EMERGENCY_PRIORITY_QUEUE_H
#include "VehicleData.h"
// A max heap of requests; it does not reorder physical lane queues.
class EmergencyPriorityQueue {
private:
    EmergencyRequest* requests; // Owned contiguous heap storage.
    int size;
    int capacity;
    bool higherPriority(const EmergencyRequest& a, const EmergencyRequest& b) const;
    void siftUp(int index);
    void siftDown(int index);
    bool grow();
public:
    explicit EmergencyPriorityQueue(int initialCapacity = 8);
    ~EmergencyPriorityQueue();
    EmergencyPriorityQueue(const EmergencyPriorityQueue&) = delete;
    EmergencyPriorityQueue& operator=(const EmergencyPriorityQueue&) = delete;
    bool insert(const EmergencyRequest& request); // O(log n) amortized; O(n) on growth.
    bool extractMax(EmergencyRequest& request); // O(log n)
    bool peek(EmergencyRequest& request) const; // O(1)
    bool isEmpty() const;
    int getSize() const;
    void clear(); // O(1), retains reusable storage.
    void display() const; // O(n), heap-array order, not sorted order.
};
#endif
