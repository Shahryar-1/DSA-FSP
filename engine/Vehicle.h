#ifndef TRAFFICMIND_VEHICLE_H
#define TRAFFICMIND_VEHICLE_H
#include "EngineConfig.h"
enum VehicleStatus { WAITING, TRAVELLING, BLOCKED, COMPLETED };
// Engine-only metadata. Type, waiting time and current intersection live in
// VehicleHashTable; this class never owns a second mutable VehicleData record.
class Vehicle {
private:
    int id;
    int originalStart;
    int route[NETWORK_SIZE];
    int routeLength;
    int routePosition; // Last intersection actually accepted by the vehicle.
    int remainingTravel;
    int lastArrivalTick;
    int lastDepartureTick;
    int lastTravelUpdateTick;
    int roadArrivalTick; // First tick at this road end, -1 before reaching it.
    VehicleStatus status;
public:
    Vehicle();
    bool initialize(int vehicleId, int start, int destination, const int* path,
                    int length, int creationTick);
    bool beginRoad(int travelTicks, int tick);
    bool advanceTravel(int tick);
    bool acceptArrival(int tick);
    bool canDepart(int tick) const;
    int getId() const;
    int getOriginalStart() const;
    int getRouteLength() const;
    int getRoutePosition() const;
    bool getRouteVertex(int index, int& vertex) const;
    int getCurrentIntersection() const;
    int getNextIntersection() const; // -1 only when no next route entry exists.
    int getRemainingTravel() const;
    int getRoadArrivalTick() const;
    VehicleStatus getStatus() const;
};
#endif
