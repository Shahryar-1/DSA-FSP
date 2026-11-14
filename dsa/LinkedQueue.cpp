#include "LinkedQueue.h"
#include <iostream>

LinkedQueue::LinkedQueue() : front(nullptr), rear(nullptr), size(0) {}
LinkedQueue::~LinkedQueue() { clear(); }
bool LinkedQueue::enqueue(int vehicleId) {
    Node* node = new Node{vehicleId, nullptr};
    if (rear != nullptr) {
        rear->next = node;
    } else {
        front = node;
    }
    rear = node;
    ++size;
    return true;
}
bool LinkedQueue::dequeue(int& vehicleId) {
    if (isEmpty()) { return false; }
    Node* removed = front;
    vehicleId = removed->vehicleId;
    front = front->next;
    delete removed;
    --size;
    if (front == nullptr) { rear = nullptr; }
    return true;
}
bool LinkedQueue::peek(int& vehicleId) const {
    if (isEmpty()) { return false; }
    vehicleId = front->vehicleId;
    return true;
}
bool LinkedQueue::contains(int vehicleId) const {
    for (Node* node = front; node != nullptr; node = node->next) {
        if (node->vehicleId == vehicleId) { return true; }
    }
    return false;
}
bool LinkedQueue::isEmpty() const { return size == 0; }
bool LinkedQueue::copyTo(int* output, int capacity, int& length) const {
    length = 0;
    if (capacity < size || capacity < 0 || (size > 0 && output == nullptr)) { return false; }
    for (const Node* node = front; node != nullptr; node = node->next) {
        output[length++] = node->vehicleId;
    }
    return true;
}
int LinkedQueue::getSize() const { return size; }
void LinkedQueue::clear() {
    int ignored;
    while (dequeue(ignored)) {}
}
void LinkedQueue::display() const {
    std::cout << "Queue front -> rear:";
    for (Node* node = front; node != nullptr; node = node->next) {
        std::cout << ' ' << node->vehicleId;
    }
    std::cout << '\n';
}

