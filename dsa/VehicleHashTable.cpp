#include "VehicleHashTable.h"
#include <iostream>
VehicleHashTable::VehicleHashTable(int configuredBucketCount)
    : bucketCount(configuredBucketCount > 0 ? configuredBucketCount : 11), size(0) {
    buckets = new Node*[bucketCount];
    for (int i = 0; i < bucketCount; ++i) { buckets[i] = nullptr; }
}
VehicleHashTable::~VehicleHashTable() {
    clear();
    delete[] buckets;
}
int VehicleHashTable::hash(int vehicleId) const { return vehicleId % bucketCount; }
// Insertion: reject duplicate keys, then prepend to the collision chain.
bool VehicleHashTable::insert(const VehicleData& vehicle) {
    if (vehicle.vehicleId < 0 || contains(vehicle.vehicleId)) { return false; }
    int bucket = hash(vehicle.vehicleId);
    buckets[bucket] = new Node{vehicle, buckets[bucket]};
    ++size;
    return true;
}
bool VehicleHashTable::search(int vehicleId, VehicleData& result) const {
    if (vehicleId < 0) { return false; }
    for (Node* node = buckets[hash(vehicleId)]; node != nullptr; node = node->next) {
        if (node->vehicle.vehicleId == vehicleId) {
            result = node->vehicle;
            return true;
        }
    }
    return false;
}
bool VehicleHashTable::update(const VehicleData& vehicle) {
    if (vehicle.vehicleId < 0) { return false; }
    for (Node* node = buckets[hash(vehicle.vehicleId)]; node != nullptr; node = node->next) {
        if (node->vehicle.vehicleId == vehicle.vehicleId) {
            node->vehicle = vehicle;
            return true;
        }
    }
    return false;
}
// Deletion: reconnect predecessor, including the special bucket-head case.
bool VehicleHashTable::remove(int vehicleId) {
    if (vehicleId < 0) { return false; }
    int bucket = hash(vehicleId);
    Node* previous = nullptr;
    Node* current = buckets[bucket];
    while (current != nullptr) {
        if (current->vehicle.vehicleId == vehicleId) {
            if (previous == nullptr) { buckets[bucket] = current->next; }
            else { previous->next = current->next; }
            delete current;
            --size;
            return true;
        }
        previous = current;
        current = current->next;
    }
    return false;
}
bool VehicleHashTable::contains(int vehicleId) const {
    VehicleData ignored;
    return search(vehicleId, ignored);
}
int VehicleHashTable::getSize() const { return size; }
void VehicleHashTable::clear() {
    for (int i = 0; i < bucketCount; ++i) {
        Node* current = buckets[i];
        while (current != nullptr) {
            Node* removed = current;
            current = current->next;
            delete removed;
        }
        buckets[i] = nullptr;
    }
    size = 0;
}
void VehicleHashTable::display() const {
    for (int i = 0; i < bucketCount; ++i) {
        std::cout << "Bucket " << i << ':';
        for (Node* node = buckets[i]; node != nullptr; node = node->next) {
            const VehicleData& vehicle = node->vehicle;
            std::cout << " [ID=" << vehicle.vehicleId << " type=" << vehicle.vehicleType
                      << " current=" << vehicle.currentIntersectionId << " destination=" << vehicle.destinationIntersectionId
                      << " arrival=" << vehicle.arrivalTime << " waiting=" << vehicle.waitingTime << ']';
        }
        std::cout << '\n';
    }
}
