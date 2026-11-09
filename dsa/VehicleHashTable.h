#ifndef TRAFFICMIND_VEHICLE_HASH_TABLE_H
#define TRAFFICMIND_VEHICLE_HASH_TABLE_H
#include "VehicleData.h"
// Central vehicle record store, indexed by nonnegative unique vehicle IDs.
class VehicleHashTable {
private:
    struct Node { VehicleData vehicle; Node* next; };
    Node** buckets; // Owned array of collision-chain heads.
    int bucketCount; // Fixed after construction; no hidden rehashing.
    int size;
    int hash(int vehicleId) const;
public:
    explicit VehicleHashTable(int configuredBucketCount = 11);
    ~VehicleHashTable();
    VehicleHashTable(const VehicleHashTable&) = delete;
    VehicleHashTable& operator=(const VehicleHashTable&) = delete;
    bool insert(const VehicleData& vehicle);
    bool search(int vehicleId, VehicleData& result) const;
    bool update(const VehicleData& vehicle);
    bool remove(int vehicleId);
    bool contains(int vehicleId) const;
    int getSize() const;
    void display() const;
    void clear();
    // Lookup/mutation average O(1) at low load; worst O(n).
    // clear/display O(bucketCount + n).
};
#endif
