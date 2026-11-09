#include "../engine/Intersection.h"
#include "TestHelper.h"
int testIntersection() {
    TestResults tests;
    RoadGraph graph(4);
    graph.addRoad(1, 0, 3);
    graph.addRoad(1, 2, 2);
    graph.addRoad(1, 3, 4);
    Intersection intersection;
    tests.check(intersection.initialize(1, graph, 2) && intersection.getLaneCount() == 3
                && intersection.getLaneTo(1) == nullptr, "only graph outgoing roads create lanes");
    tests.check(intersection.getLaneTo(3)->getId() == 7
                && intersection.getLaneTo(3)->getIntersectionId() == 1, "consistent movement IDs");
    tests.check(intersection.getTotalQueued() == 0 && intersection.getAverageWaitingTime() == 0.0
                && intersection.getCongestionLevel() == LOW, "empty intersection statistics");
    intersection.getLaneTo(0)->addVehicle(1);
    intersection.getLaneTo(0)->addVehicle(2);
    tests.check(intersection.getCongestionLevel() == LOW, "below forty percent is low");
    intersection.getLaneTo(2)->addVehicle(3);
    tests.check(intersection.getCongestionLevel() == MODERATE && intersection.getOccupancyPercent() == 50.0, "half occupancy moderate");
    intersection.getLaneTo(2)->addVehicle(4);
    intersection.getLaneTo(3)->addVehicle(5);
    tests.check(intersection.getCongestionLevel() == HIGH && intersection.getTotalCapacity() == 6, "at least seventy-five percent high");
    intersection.getLaneTo(0)->addWaitingTime(6);
    intersection.getLaneTo(2)->addWaitingTime(4);
    tests.check(intersection.getTotalWaitingTime() == 10 && intersection.getAverageWaitingTime() == 2.0, "aggregate actual waiting statistics");
    intersection.recordDeparture();
    tests.check(intersection.getProcessedCount() == 1, "departure processing counter");
    RoadGraph isolated(4);
    intersection.initialize(0, isolated, 2);
    tests.check(intersection.getLaneCount() == 0 && intersection.getOccupancyPercent() == 0.0
                && intersection.getAverageWaitingTime() == 0.0 && intersection.getProcessedCount() == 0, "no-road intersection avoids division by zero");
    RoadGraph boundaryGraph(4);
    boundaryGraph.addRoad(0, 1, 1);
    intersection.initialize(0, boundaryGraph, 4);
    intersection.getLaneTo(1)->addVehicle(1);
    intersection.getLaneTo(1)->addVehicle(2);
    intersection.getLaneTo(1)->addVehicle(3);
    tests.check(intersection.getOccupancyPercent() == 75.0 && intersection.getCongestionLevel() == HIGH, "exact high boundary");
    intersection.initialize(0, boundaryGraph, 5);
    intersection.getLaneTo(1)->addVehicle(1);
    intersection.getLaneTo(1)->addVehicle(2);
    tests.check(intersection.getOccupancyPercent() == 40.0 && intersection.getCongestionLevel() == MODERATE, "exact moderate boundary");
    return tests.finish();
}
#ifndef TRAFFICMIND_ENGINE_TESTS
int main() { return testIntersection(); }
#endif
