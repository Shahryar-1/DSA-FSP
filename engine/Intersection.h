#ifndef TRAFFICMIND_INTERSECTION_H
#define TRAFFICMIND_INTERSECTION_H
#include "Lane.h"
#include "SignalController.h"
#include "../dsa/RoadGraph.h"
enum CongestionLevel { LOW, MODERATE, HIGH };
class Intersection {
private:
    int id;
    Lane lanes[NETWORK_SIZE]; // Fixed slots, only configured outgoing roads are enabled.
    int destinations[NETWORK_SIZE]; // Maps signal movement index to next intersection.
    int laneCount;
    int processedVehicles;
    SignalController signals;
public:
    Intersection();
    Intersection(const Intersection&) = delete;
    Intersection& operator=(const Intersection&) = delete;
    bool initialize(int intersectionId, const RoadGraph& graph, int laneCapacity);
    int getId() const;
    int getLaneCount() const;
    int getMovementForDestination(int destination) const;
    Lane* getLane(int movement);
    const Lane* getLane(int movement) const;
    Lane* getLaneTo(int destination);
    const Lane* getLaneTo(int destination) const;
    SignalController& getSignals();
    const SignalController& getSignals() const;
    void recordDeparture();
    int getProcessedCount() const;
    int getTotalQueued() const;
    int getTotalCapacity() const;
    long long getTotalWaitingTime() const;
    double getAverageWaitingTime() const;
    double getOccupancyPercent() const;
    CongestionLevel getCongestionLevel() const;
    void display() const;
};
#endif
