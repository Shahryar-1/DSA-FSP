#include "Lane.h"
#include "EngineConfig.h"
#include <iostream>
Lane::Lane() : laneId(-1), intersectionId(-1), nextIntersectionId(-1),
    capacity(0), totalWaitingTime(0) {}
bool Lane::initialize(int id, int parent, int next, int maximumCapacity) {
    if (id < 0 || parent < 0 || parent >= NETWORK_SIZE || next < 0
        || next >= NETWORK_SIZE || parent == next || maximumCapacity < 1
        || maximumCapacity > MAX_SIMULATION_VEHICLES) { return false; }
    clear();
    laneId = id;
    intersectionId = parent;
    nextIntersectionId = next;
    capacity = maximumCapacity;
    return true;
}
bool Lane::addVehicle(int vehicleId) {
    if (laneId < 0 || vehicleId <= 0 || isFull() || contains(vehicleId)) { return false; }
    return vehicles.enqueue(vehicleId);
}
bool Lane::removeVehicle(int& vehicleId) { return vehicles.dequeue(vehicleId); }
bool Lane::peek(int& vehicleId) const { return vehicles.peek(vehicleId); }
bool Lane::contains(int vehicleId) const { return vehicles.contains(vehicleId); }
bool Lane::copyVehicleIds(int* output, int capacity, int& length) const {
    return vehicles.copyTo(output, capacity, length);
}
bool Lane::isEmpty() const { return vehicles.isEmpty(); }
bool Lane::isFull() const { return getLength() >= capacity; }
int Lane::getLength() const { return vehicles.getSize(); }
int Lane::getCapacity() const { return capacity; }
int Lane::getId() const { return laneId; }
int Lane::getIntersectionId() const { return intersectionId; }
int Lane::getNextIntersectionId() const { return nextIntersectionId; }
void Lane::clear() { vehicles.clear(); totalWaitingTime = 0; }
void Lane::resetWaitingStatistics() { totalWaitingTime = 0; }
void Lane::addWaitingTime(int waitingTime) {
    if (waitingTime > 0) { totalWaitingTime += waitingTime; }
}
long long Lane::getTotalWaitingTime() const { return totalWaitingTime; }
double Lane::getAverageWaitingTime() const {
    return isEmpty() ? 0.0 : static_cast<double>(totalWaitingTime) / getLength();
}
void Lane::display() const {
    std::cout << "Lane " << intersectionId << " -> " << nextIntersectionId
              << " [ID=" << laneId << "] queued=" << getLength() << '/' << capacity
              << " total wait=" << totalWaitingTime << " average wait=" << getAverageWaitingTime() << '\n';
    vehicles.display();
}
