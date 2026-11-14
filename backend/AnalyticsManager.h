#ifndef TRAFFICMIND_ANALYTICS_MANAGER_H
#define TRAFFICMIND_ANALYTICS_MANAGER_H
#include "../engine/TrafficEngine.h"
struct TrafficStatistics {
    int totalGenerated, waitingVehicles, travellingVehicles, blockedVehicles, completedVehicles;
    long long totalWaitingTime;
    double averageWaitingTime;
    int maximumWaitingTime;
    int totalIntersections, activeIntersections, totalQueuedVehicles, totalLaneCapacity;
    int processedPerIntersection[NETWORK_SIZE];
    int emergencyVehiclesGenerated, emergencyVehiclesHandled;
    double congestionPercent;
    CongestionLevel congestion;
    int simulationTick;
};
class AnalyticsManager {
public:
    TrafficStatistics calculate(const TrafficEngine& engine) const;
    static double occupancy(int queued, int capacity);
    static CongestionLevel classify(double percent);
};
#endif
