#ifndef TRAFFICMIND_LINKED_QUEUE_H
#define TRAFFICMIND_LINKED_QUEUE_H

// Owns nodes containing IDs, never copies of vehicle state.
class LinkedQueue {
private:
    struct Node { int vehicleId; Node* next; };
    Node* front; // Oldest item; null exactly when empty.
    Node* rear;  // Newest item, allowing constant-time insertion.
    int size;
public:
    LinkedQueue();
    ~LinkedQueue();
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;
    bool enqueue(int vehicleId); // O(1); IDs may also be graph vertices.
    bool dequeue(int& vehicleId); // O(1), output unchanged on failure.
    bool peek(int& vehicleId) const; // O(1)
    bool contains(int vehicleId) const; // O(n), read-only membership check.
    // O(n), copies front-to-rear without mutation. Failure sets length=0,
    // leaves output untouched. nullptr is allowed only for an empty queue.
    bool copyTo(int* output, int capacity, int& length) const;
    bool isEmpty() const;
    int getSize() const;
    void clear(); // O(n)
    void display() const; // O(n), optional debug presentation.
};
#endif

