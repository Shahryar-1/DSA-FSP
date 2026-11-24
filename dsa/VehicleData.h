#ifndef TRAFFICMIND_VEHICLE_DATA_H
#define TRAFFICMIND_VEHICLE_DATA_H
// Shared enumerations and records used across the data structures and the simulation.
enum VehicleType { NORMAL, AMBULANCE, FIRE_TRUCK, POLICE_CAR };
enum NodeType { JUNCTION, HOSPITAL, FIRE_STATION, POLICE_STATION };
enum CongestionLevel { FREE_FLOW, MODERATE, HEAVY, JAMMED };
// One pending emergency call. Larger priority is served first; ties go to the
// earlier request time, then the lower sequence number.
struct EmergencyRequest {
    int requestId;
    int priority;
    int requestTime;
    int sequenceNumber;
    int incidentNode;
    VehicleType type;
};
#endif
