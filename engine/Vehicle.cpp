#include "Vehicle.h"
Vehicle::Vehicle() : id(0), originalStart(-1), routeLength(0), routePosition(0),
    remainingTravel(0), lastArrivalTick(0), lastDepartureTick(-1),
    lastTravelUpdateTick(-1), roadArrivalTick(-1), status(COMPLETED) {
    for (int i = 0; i < NETWORK_SIZE; ++i) { route[i] = -1; }
}
bool Vehicle::initialize(int vehicleId, int start, int destination, const int* path,
                         int length, int creationTick) {
    if (vehicleId <= 0 || creationTick < 0 || path == nullptr
        || length < 1 || length > NETWORK_SIZE || start < 0 || start >= NETWORK_SIZE
        || destination < 0 || destination >= NETWORK_SIZE
        || path[0] != start || path[length - 1] != destination) { return false; }
    for (int i = 0; i < length; ++i) {
        if (path[i] < 0 || path[i] >= NETWORK_SIZE) { return false; }
        for (int j = 0; j < i; ++j) {
            if (path[i] == path[j]) { return false; }
        }
    }
    id = vehicleId;
    originalStart = start;
    routeLength = length;
    routePosition = 0;
    remainingTravel = 0;
    lastArrivalTick = creationTick;
    lastDepartureTick = -1;
    lastTravelUpdateTick = -1;
    roadArrivalTick = -1;
    status = length == 1 ? COMPLETED : WAITING;
    for (int i = 0; i < length; ++i) { route[i] = path[i]; }
    return true;
}
bool Vehicle::canDepart(int tick) const {
    return id > 0 && status == WAITING && tick > lastArrivalTick;
}
bool Vehicle::beginRoad(int travelTicks, int tick) {
    if (!canDepart(tick) || travelTicks <= 0 || getNextIntersection() == -1) { return false; }
    remainingTravel = travelTicks;
    lastDepartureTick = tick;
    roadArrivalTick = -1;
    status = TRAVELLING;
    return true;
}
bool Vehicle::advanceTravel(int tick) {
    if (status != TRAVELLING || tick <= lastDepartureTick || tick <= lastTravelUpdateTick) { return false; }
    lastTravelUpdateTick = tick;
    --remainingTravel;
    if (remainingTravel == 0) { status = BLOCKED; roadArrivalTick = tick; }
    return true;
}
bool Vehicle::acceptArrival(int tick) {
    if (status != BLOCKED || remainingTravel != 0 || tick <= lastDepartureTick
        || getNextIntersection() == -1) { return false; }
    ++routePosition;
    lastArrivalTick = tick;
    status = routePosition == routeLength - 1 ? COMPLETED : WAITING;
    return true;
}
int Vehicle::getId() const { return id; }
int Vehicle::getOriginalStart() const { return originalStart; }
int Vehicle::getRouteLength() const { return routeLength; }
int Vehicle::getRoutePosition() const { return routePosition; }
bool Vehicle::getRouteVertex(int index, int& vertex) const {
    if (index < 0 || index >= routeLength) { return false; }
    vertex = route[index];
    return true;
}
int Vehicle::getCurrentIntersection() const {
    return routeLength == 0 ? -1 : route[routePosition];
}
int Vehicle::getNextIntersection() const {
    return routePosition + 1 < routeLength ? route[routePosition + 1] : -1;
}
int Vehicle::getRemainingTravel() const { return remainingTravel; }
int Vehicle::getRoadArrivalTick() const { return roadArrivalTick; }
VehicleStatus Vehicle::getStatus() const { return status; }
