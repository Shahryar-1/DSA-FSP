#include "TrafficManager.h"
TrafficManager::TrafficManager(int capacity) : engine(capacity), lastError("") {}
void TrafficManager::initializeNetwork() { reset(); }
bool TrafficManager::addVehicle(VehicleType type, int source, int destination, int& id) {
    bool result = engine.generateVehicle(type, source, destination, id);
    lastError = engine.getLastError();
    return result;
}
bool TrafficManager::addEmergencyVehicle(VehicleType type, int source, int destination, int& id) {
    if (type != AMBULANCE && type != FIRE_TRUCK) {
        lastError = "Emergency type must be AMBULANCE or FIRE_TRUCK.";
        return false;
    }
    return addVehicle(type, source, destination, id);
}
bool TrafficManager::step() {
    bool result = engine.stepSimulation();
    lastError = engine.getLastError();
    return result;
}
void TrafficManager::reset() { engine.reset(); lastError = ""; }
const Vehicle* TrafficManager::getVehicleInformation(int id) const { return engine.getVehicle(id); }
bool TrafficManager::getVehicleData(int id, VehicleData& data) const { return engine.getVehicleData(id, data); }
const Intersection* TrafficManager::getIntersectionInformation(int id) const { return engine.getIntersection(id); }
const TrafficEngine& TrafficManager::getTrafficEngine() const { return engine; }
int TrafficManager::getCurrentTick() const { return engine.getTick(); }
const char* TrafficManager::getLastError() const { return lastError; }
