#include "MinHeap.h"
#include <climits>
MinHeap::MinHeap(int initialCapacity)
    : size(0), capacity(initialCapacity > 0 ? initialCapacity : 16) {
    items = new HeapItem[capacity];
}
MinHeap::~MinHeap() { delete[] items; }
bool MinHeap::lessThan(const HeapItem& a, const HeapItem& b) const {
    if (a.key != b.key) { return a.key < b.key; }
    return a.id < b.id;
}
bool MinHeap::grow() {
    if (capacity > INT_MAX / 2) { return false; }
    int newCapacity = capacity * 2;
    HeapItem* expanded = new HeapItem[newCapacity];
    for (int i = 0; i < size; ++i) { expanded[i] = items[i]; }
    delete[] items;
    items = expanded;
    capacity = newCapacity;
    return true;
}
void MinHeap::siftUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (!lessThan(items[index], items[parent])) { break; }
        HeapItem temporary = items[parent];
        items[parent] = items[index];
        items[index] = temporary;
        index = parent;
    }
}
void MinHeap::siftDown(int index) {
    while (index < size / 2) {
        int child = index * 2 + 1;
        if (child + 1 < size && lessThan(items[child + 1], items[child])) { ++child; }
        if (!lessThan(items[child], items[index])) { break; }
        HeapItem temporary = items[index];
        items[index] = items[child];
        items[child] = temporary;
        index = child;
    }
}
bool MinHeap::push(long long key, int id) {
    if (size == capacity && !grow()) { return false; }
    items[size].key = key;
    items[size].id = id;
    siftUp(size);
    ++size;
    return true;
}
bool MinHeap::pop(HeapItem& out) {
    if (isEmpty()) { return false; }
    out = items[0];
    --size;
    if (size > 0) {
        items[0] = items[size];
        siftDown(0);
    }
    return true;
}
bool MinHeap::peek(HeapItem& out) const {
    if (isEmpty()) { return false; }
    out = items[0];
    return true;
}
bool MinHeap::isEmpty() const { return size == 0; }
int MinHeap::getSize() const { return size; }
void MinHeap::clear() { size = 0; }
