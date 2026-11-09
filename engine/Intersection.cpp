#include "Intersection.h"
#include <iostream>
Intersection::Intersection() : id(-1), laneCount(0), processedVehicles(0) {
    for (int i = 0; i < NETWORK_SIZE; ++i) { destinations[i] = -1; }
}
bool Intersection::initialize(int intersectionId, const RoadGraph& graph, int laneCapacity) {
    if (graph.getVertexCount() != NETWORK_SIZE || intersectionId < 0
        || intersectionId >= NETWORK_SIZE || laneCapacity < 1
        || laneCapacity > MAX_SIMULATION_VEHICLES) { return false; }
    id = intersectionId;
    processedVehicles = 0;
    laneCount = 0;
    for (int next = 0; next < NETWORK_SIZE; ++next) {
        lanes[next].clear();
        destinations[next] = -1;
    }
    for (int next = 0; next < NETWORK_SIZE; ++next) {
        if (graph.hasRoad(id, next)) {
            lanes[next].initialize(id * NETWORK_SIZE + next, id, next, laneCapacity);
            destinations[laneCount++] = next;
        }
    }
    return signals.initialize(laneCount);
}
int Intersection::getId() const { return id; }
int Intersection::getLaneCount() const { return laneCount; }
int Intersection::getMovementForDestination(int destination) const {
    for (int movement = 0; movement < laneCount; ++movement) {
        if (destinations[movement] == destination) { return movement; }
    }
    return -1;
}
Lane* Intersection::getLane(int movement) {
    return movement >= 0 && movement < laneCount ? &lanes[destinations[movement]] : nullptr;
}
const Lane* Intersection::getLane(int movement) const {
    return movement >= 0 && movement < laneCount ? &lanes[destinations[movement]] : nullptr;
}
Lane* Intersection::getLaneTo(int destination) {
    return getLane(getMovementForDestination(destination));
}
const Lane* Intersection::getLaneTo(int destination) const {
    return getLane(getMovementForDestination(destination));
}
SignalController& Intersection::getSignals() { return signals; }
const SignalController& Intersection::getSignals() const { return signals; }
void Intersection::recordDeparture() { ++processedVehicles; }
int Intersection::getProcessedCount() const { return processedVehicles; }
int Intersection::getTotalQueued() const {
    int queued = 0;
    for (int i = 0; i < laneCount; ++i) { queued += getLane(i)->getLength(); }
    return queued;
}
int Intersection::getTotalCapacity() const {
    int capacity = 0;
    for (int i = 0; i < laneCount; ++i) { capacity += getLane(i)->getCapacity(); }
    return capacity;
}
long long Intersection::getTotalWaitingTime() const {
    long long waiting = 0;
    for (int i = 0; i < laneCount; ++i) { waiting += getLane(i)->getTotalWaitingTime(); }
    return waiting;
}
double Intersection::getAverageWaitingTime() const {
    return getTotalQueued() == 0 ? 0.0 : static_cast<double>(getTotalWaitingTime()) / getTotalQueued();
}
double Intersection::getOccupancyPercent() const {
    return getTotalCapacity() == 0 ? 0.0 : getTotalQueued() * 100.0 / getTotalCapacity();
}
CongestionLevel Intersection::getCongestionLevel() const {
    double occupancy = getOccupancyPercent();
    if (occupancy >= 75.0) { return HIGH; }
    if (occupancy >= 40.0) { return MODERATE; }
    return LOW;
}
void Intersection::display() const {
    const char* stateName = signals.getState() == GREEN ? "GREEN" : signals.getState() == YELLOW ? "YELLOW" : "RED";
    const char* congestionName = getCongestionLevel() == HIGH ? "HIGH" : getCongestionLevel() == MODERATE ? "MODERATE" : "LOW";
    const Lane* active = getLane(signals.getActiveLane());
    std::cout << "Intersection " << id << " signal=" << stateName << " remaining=" << signals.getRemainingTicks();
    if (active != nullptr) { std::cout << " movement=" << id << "->" << active->getNextIntersectionId(); }
    std::cout << " processed=" << processedVehicles << " occupancy=" << getOccupancyPercent()
              << "% congestion=" << congestionName << " total wait=" << getTotalWaitingTime()
              << " average wait=" << getAverageWaitingTime() << '\n';
    for (int i = 0; i < laneCount; ++i) { getLane(i)->display(); }
}
