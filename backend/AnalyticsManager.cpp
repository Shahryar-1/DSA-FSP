#include "AnalyticsManager.h"
double AnalyticsManager::occupancy(int queued, int capacity) {
    return capacity > 0 ? queued * 100.0 / capacity : 0.0;
}
CongestionLevel AnalyticsManager::classify(double percent) {
    return percent >= 75.0 ? HIGH : percent >= 40.0 ? MODERATE : LOW;
}
TrafficStatistics AnalyticsManager::calculate(const TrafficEngine& e) const {
    TrafficStatistics s = {};
    s.totalGenerated = e.getTotalGenerated();
    s.waitingVehicles = e.getCount(WAITING);
    s.travellingVehicles = e.getCount(TRAVELLING);
    s.blockedVehicles = e.getCount(BLOCKED);
    s.completedVehicles = e.getCompletedCount();
    s.simulationTick = e.getTick();
    s.totalIntersections = e.getGraph().getVertexCount();
    for (int id = 1; id <= s.totalGenerated; ++id) {
        VehicleData data;
        e.getVehicleData(id, data);
        s.totalWaitingTime += data.waitingTime;
        if (data.waitingTime > s.maximumWaitingTime) { s.maximumWaitingTime = data.waitingTime; }
        if (data.vehicleType != NORMAL) {
            ++s.emergencyVehiclesGenerated;
            // A served movement ticket is NOT a completed emergency trip.
            if (e.getVehicle(id)->getStatus() == COMPLETED) { ++s.emergencyVehiclesHandled; }
        }
    }
    s.averageWaitingTime = s.totalGenerated ? static_cast<double>(s.totalWaitingTime) / s.totalGenerated : 0.0;
    for (int id = 0; id < s.totalIntersections; ++id) {
        const Intersection& intersection = *e.getIntersection(id);
        s.totalQueuedVehicles += intersection.getTotalQueued();
        s.totalLaneCapacity += intersection.getTotalCapacity();
        s.processedPerIntersection[id] = intersection.getProcessedCount();
        if (intersection.getTotalQueued() > 0) { ++s.activeIntersections; }
    }
    s.congestionPercent = occupancy(s.totalQueuedVehicles, s.totalLaneCapacity);
    s.congestion = classify(s.congestionPercent);
    return s;
}
