#ifndef TRAFFICMIND_EMERGENCY_MANAGER_H
#define TRAFFICMIND_EMERGENCY_MANAGER_H
#include "EngineConfig.h"
#include "../dsa/EmergencyPriorityQueue.h"
enum EmergencyState { EMERGENCY_NONE, EMERGENCY_PENDING, EMERGENCY_ACTIVE, EMERGENCY_SERVED };
struct EmergencyTicket {
    int vehicleId;
    int intersectionId;
    int movement;
    int sequenceNumber;
    EmergencyState state;
};
// Heap determines ordering. The fixed ticket array tracks request validity;
// it is not a second priority queue. One request may be active globally.
class EmergencyManager {
private:
    EmergencyPriorityQueue pending;
    EmergencyTicket tickets[MAX_SIMULATION_VEHICLES];
    int activeId;
    int nextSequence;
public:
    EmergencyManager();
    EmergencyManager(const EmergencyManager&) = delete;
    EmergencyManager& operator=(const EmergencyManager&) = delete;
    bool registerRequest(int vehicleId, VehicleType type, int intersection, int movement, int tick);
    bool activateNext(EmergencyTicket& ticket);
    bool getActive(EmergencyTicket& ticket) const;
    bool getTicket(int vehicleId, EmergencyTicket& ticket) const;
    bool completeMovement(int vehicleId, int intersection);
    int getPendingCount() const;
    void clear();
};
#endif
