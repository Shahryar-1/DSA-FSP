#include "EmergencyManager.h"
#include <climits>
EmergencyManager::EmergencyManager() : activeId(0), nextSequence(0) { clear(); }
bool EmergencyManager::registerRequest(int vehicleId, VehicleType type, int intersection, int movement, int tick) {
    if (vehicleId <= 0 || vehicleId > MAX_SIMULATION_VEHICLES
        || (type != AMBULANCE && type != FIRE_TRUCK) || intersection < 0
        || intersection >= NETWORK_SIZE || movement < 0 || movement >= NETWORK_SIZE
        || tick < 0 || nextSequence == INT_MAX) { return false; }
    EmergencyTicket& ticket = tickets[vehicleId - 1];
    if (ticket.state == EMERGENCY_PENDING || ticket.state == EMERGENCY_ACTIVE) { return false; }
    int priority = type == AMBULANCE ? 3 : 2;
    if (!pending.insert({vehicleId, priority, tick, nextSequence})) { return false; }
    ticket = {vehicleId, intersection, movement, nextSequence, EMERGENCY_PENDING};
    ++nextSequence;
    return true;
}
bool EmergencyManager::activateNext(EmergencyTicket& ticket) {
    if (getActive(ticket)) { return true; }
    EmergencyRequest request;
    while (pending.extractMax(request)) {
        EmergencyTicket& candidate = tickets[request.vehicleId - 1];
        // A pending vehicle may already have passed on ordinary green.
        // Sequence validation also rejects an old request from a previous hop.
        if (candidate.state == EMERGENCY_PENDING && candidate.sequenceNumber == request.sequenceNumber) {
            candidate.state = EMERGENCY_ACTIVE;
            activeId = candidate.vehicleId;
            ticket = candidate;
            return true;
        }
    }
    return false;
}
bool EmergencyManager::getActive(EmergencyTicket& ticket) const {
    if (activeId == 0) { return false; }
    ticket = tickets[activeId - 1];
    return true;
}
bool EmergencyManager::getTicket(int vehicleId, EmergencyTicket& ticket) const {
    if (vehicleId <= 0 || vehicleId > MAX_SIMULATION_VEHICLES
        || tickets[vehicleId - 1].state == EMERGENCY_NONE) { return false; }
    ticket = tickets[vehicleId - 1];
    return true;
}
bool EmergencyManager::completeMovement(int vehicleId, int intersection) {
    if (vehicleId <= 0 || vehicleId > MAX_SIMULATION_VEHICLES) { return false; }
    EmergencyTicket& ticket = tickets[vehicleId - 1];
    if (ticket.intersectionId != intersection
        || (ticket.state != EMERGENCY_PENDING && ticket.state != EMERGENCY_ACTIVE)) { return false; }
    ticket.state = EMERGENCY_SERVED;
    if (activeId == vehicleId) { activeId = 0; }
    return true;
}
int EmergencyManager::getPendingCount() const {
    int count = 0;
    for (int i = 0; i < MAX_SIMULATION_VEHICLES; ++i) {
        if (tickets[i].state == EMERGENCY_PENDING) { ++count; }
    }
    return count;
}
void EmergencyManager::clear() {
    pending.clear();
    activeId = 0;
    nextSequence = 0;
    for (int i = 0; i < MAX_SIMULATION_VEHICLES; ++i) {
        tickets[i] = {0, -1, -1, -1, EMERGENCY_NONE};
    }
}
