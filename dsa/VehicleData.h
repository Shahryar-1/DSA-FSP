#ifndef TRAFFICMIND_VEHICLE_DATA_H
#define TRAFFICMIND_VEHICLE_DATA_H

enum VehicleType { NORMAL, AMBULANCE, FIRE_TRUCK };
struct VehicleData {
    int vehicleId;
    VehicleType vehicleType;
    int currentIntersectionId;
    int destinationIntersectionId;
    int arrivalTime;
    int waitingTime;
};
struct EmergencyRequest {
    int vehicleId;
    int priority;
    int requestTime;
    int sequenceNumber;
};
enum ActionType { VEHICLE_GENERATED, EMERGENCY_REGISTERED, ROAD_UPDATED, SIGNAL_EVENT };
struct TrafficAction {
    int actionId;
    ActionType actionType;
    int vehicleId;
    int intersectionId;
    int simulationTime;
};
#endif
