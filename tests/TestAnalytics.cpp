#include "../backend/AnalyticsManager.h"
#include "TestHelper.h"
#include <cmath>
int testAnalytics() {
    TestResults t;
    AnalyticsManager a;
    TrafficEngine e;
    TrafficStatistics s = a.calculate(e);
    t.check(s.totalGenerated == 0 && s.averageWaitingTime == 0 && s.totalLaneCapacity == 100
        && s.totalIntersections == 4 && s.activeIntersections == 0, "empty analytics");
    t.check(a.occupancy(0, 0) == 0 && a.classify(39.99) == LOW
        && a.classify(40) == MODERATE && a.classify(75) == HIGH, "zero capacity and threshold boundaries");
    int id;
    for (int i = 0; i < 3; ++i) { e.generateVehicle(NORMAL, 0, 1, id); }
    s = a.calculate(e);
    t.check(s.waitingVehicles == 3 && s.totalQueuedVehicles == 3 && s.congestionPercent == 3
        && s.activeIntersections == 1, "waiting and real lane occupancy");
    e.stepSimulation(); s = a.calculate(e);
    t.check(s.travellingVehicles == 1 && s.completedVehicles == 0 && s.waitingVehicles == 2
        && s.totalWaitingTime == 2 && s.maximumWaitingTime == 1
        && std::fabs(s.averageWaitingTime - 2.0/3) < 0.000001 && s.processedPerIntersection[0] == 1, "departure not completion; all-generated waiting average");
    e.runTicks(20); s = a.calculate(e);
    t.check(s.completedVehicles == 3 && s.totalWaitingTime == 3 && s.maximumWaitingTime == 2
        && s.averageWaitingTime == 1 && s.simulationTick == 21, "travel does not accumulate waiting; completed retained");
    e.reset(); e.generateVehicle(AMBULANCE, 0, 1, id); e.stepSimulation(); s = a.calculate(e);
    t.check(s.emergencyVehiclesGenerated == 1 && s.emergencyVehiclesHandled == 0, "served request not completed emergency");
    e.runTicks(3); s = a.calculate(e);
    t.check(s.emergencyVehiclesHandled == 1, "emergency handled at destination");
    TrafficEngine blocked(1);
    blocked.generateVehicle(NORMAL, 0, 3, id); blocked.runTicks(3);
    blocked.generateVehicle(NORMAL, 1, 3, id); blocked.stepSimulation(); s = a.calculate(blocked);
    t.check(s.blockedVehicles == 1 && s.totalGenerated == s.waitingVehicles + s.travellingVehicles
        + s.blockedVehicles + s.completedVehicles && s.totalWaitingTime == 0, "blocked included in conservation but not queued wait");
    TrafficEngine isolated;
    for (int from = 0; from < 4; ++from) {
        for (int to = 0; to < 4; ++to) { isolated.removeRoad(from, to); }
    }
    s = a.calculate(isolated);
    t.check(s.totalLaneCapacity == 0 && s.congestionPercent == 0 && s.congestion == LOW, "actual no-road network safe");
    return t.finish();
}
#ifndef TRAFFICMIND_BACKEND_TESTS
int main() { return testAnalytics(); }
#endif
