#ifndef TRAFFICMIND_MIN_HEAP_H
#define TRAFFICMIND_MIN_HEAP_H
// Binary min-heap of (key, id) pairs. Equal keys are ordered by smaller id so
// results are deterministic. For a max-heap, push the negated key.
// Used by: Dijkstra / A* (frontier), top-K congested roads, signal selection.
struct HeapItem {
    long long key;
    int id;
};
class MinHeap {
private:
    HeapItem* items; // Owned contiguous storage.
    int size;
    int capacity;
    bool lessThan(const HeapItem& a, const HeapItem& b) const;
    void siftUp(int index);
    void siftDown(int index);
    bool grow();
public:
    explicit MinHeap(int initialCapacity = 16);
    ~MinHeap();
    MinHeap(const MinHeap&) = delete;
    MinHeap& operator=(const MinHeap&) = delete;
    bool push(long long key, int id); // O(log n) amortized
    bool pop(HeapItem& out);          // O(log n); output unchanged on failure
    bool peek(HeapItem& out) const;   // O(1)
    bool isEmpty() const;
    int getSize() const;
    void clear();                     // O(1)
};
#endif
