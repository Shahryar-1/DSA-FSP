#include "Demonstrations.h"
#include "../dsa/LinkedQueue.h"
#include "../dsa/EmergencyPriorityQueue.h"
#include "../dsa/TrafficActionStack.h"
#include "../dsa/VehicleHashTable.h"
#include "../dsa/RoadGraph.h"
#include <iostream>

// Fixed fixtures demonstrate Module 1 only, without simulating traffic.
static void populateRoads(RoadGraph& graph) {
    graph.addRoad(0, 1, 4);
    graph.addRoad(0, 2, 1);
    graph.addRoad(2, 1, 2);
    graph.addRoad(1, 3, 1);
    graph.addRoad(2, 3, 7);
    graph.addRoad(3, 4, 3);
    graph.addBidirectionalRoad(4, 5, 2);
}
static void printRoute(const int* path, int length, long long distance) {
    std::cout << "Shortest route:";
    for (int i = 0; i < length; ++i) { std::cout << ' ' << path[i]; }
    std::cout << " | cost=" << distance << '\n';
}
void demonstrateQueue() {
    std::cout << "\n=== Lane queue: FIFO ===\n";
    LinkedQueue lane;
    lane.enqueue(101);
    lane.enqueue(102);
    lane.enqueue(103);
    lane.display();
    int vehicleId;
    if (lane.dequeue(vehicleId)) { std::cout << "First departure ID=" << vehicleId << '\n'; }
    lane.display();
}
void demonstrateHeap() {
    std::cout << "\n=== Emergency requests: max heap ===\n";
    EmergencyPriorityQueue emergencies;
    emergencies.insert({103, 2, 1, 0});
    emergencies.insert({102, 3, 2, 1});
    emergencies.insert({105, 3, 2, 2});
    emergencies.display();
    EmergencyRequest request;
    while (emergencies.extractMax(request)) {
        std::cout << "Next request ID=" << request.vehicleId << " priority=" << request.priority << '\n';
    }
}
void demonstrateStack() {
    std::cout << "\n=== Recent actions: LIFO ===\n";
    TrafficActionStack history;
    history.push({1, VEHICLE_GENERATED, 101, 0, 0});
    history.push({2, EMERGENCY_REGISTERED, 102, 0, 2});
    history.display();
    TrafficAction action;
    if (history.pop(action)) { std::cout << "Most recent action ID=" << action.actionId << '\n'; }
    std::cout << "Popping history does not undo the event.\n";
}
void demonstrateHashTable() {
    std::cout << "\n=== Vehicle records: separate chaining ===\n";
    VehicleHashTable vehicles(3);
    vehicles.insert({101, NORMAL, 0, 5, 0, 0});
    vehicles.insert({104, AMBULANCE, 1, 5, 1, 0});
    vehicles.display();
    VehicleData vehicle;
    if (vehicles.search(104, vehicle)) {
        vehicle.waitingTime = 4;
        vehicles.update(vehicle);
        std::cout << "Updated ID=" << vehicle.vehicleId << " waiting=" << vehicle.waitingTime << '\n';
    }
    std::cout << "Duplicate accepted=" << vehicles.insert({101, NORMAL, 0, 5, 0, 0}) << '\n';
}
void demonstrateGraph() {
    std::cout << "\n=== Road network: BFS and Dijkstra ===\n";
    RoadGraph roads(6);
    populateRoads(roads);
    roads.displayGraph();
    int path[6];
    int length;
    long long distance;
    if (roads.bfs(0, path, 6, length)) {
        std::cout << "BFS from 0:";
        for (int i = 0; i < length; ++i) { std::cout << ' ' << path[i]; }
        std::cout << '\n';
    }
    if (roads.dijkstra(0, 5, path, 6, length, distance)) { printRoute(path, length, distance); }
    else { std::cout << "No valid route found.\n"; }
}
void demonstrateIntegration() {
    std::cout << "\n=== TrafficMind Module 1 integration ===\n";
    RoadGraph roads(6);
    populateRoads(roads);
    VehicleHashTable vehicles(11);
    vehicles.insert({101, NORMAL, 0, 5, 0, 0});
    vehicles.insert({102, AMBULANCE, 0, 5, 1, 0});
    vehicles.insert({103, FIRE_TRUCK, 2, 4, 2, 0});
    vehicles.insert({104, NORMAL, 1, 4, 3, 0});
    vehicles.insert({105, NORMAL, 3, 5, 4, 0});
    LinkedQueue laneA;
    LinkedQueue laneB;
    laneA.enqueue(101);
    laneA.enqueue(102);
    laneB.enqueue(103);
    std::cout << "Lane A\n";
    laneA.display();
    std::cout << "Lane B\n";
    laneB.display();
    VehicleData ambulance;
    if (!vehicles.search(102, ambulance)) {
        std::cout << "Error: sample ambulance record missing.\n";
        return;
    }
    std::cout << "Found vehicle ID=" << ambulance.vehicleId << " type=ambulance\n";
    int path[6];
    int length;
    long long distance;
    if (roads.dijkstra(ambulance.currentIntersectionId, ambulance.destinationIntersectionId,
                       path, 6, length, distance)) {
        printRoute(path, length, distance);
    } else { std::cout << "Error: sample ambulance route unavailable.\n"; }
    EmergencyPriorityQueue emergencies;
    emergencies.insert({103, 2, 2, 0});
    emergencies.insert({ambulance.vehicleId, 3, 3, 1});
    EmergencyRequest next;
    if (emergencies.extractMax(next)) {
        std::cout << "Highest emergency ID=" << next.vehicleId << " priority=" << next.priority << '\n';
    }
    TrafficActionStack history;
    history.push({1, VEHICLE_GENERATED, 101, 0, 0});
    history.push({2, ROAD_UPDATED, 0, 4, 1});
    history.push({3, EMERGENCY_REGISTERED, 102, 0, 3});
    TrafficAction recent;
    if (history.peek(recent)) {
        std::cout << "Most recent action ID=" << recent.actionId << " vehicle=" << recent.vehicleId << '\n';
    }
    std::cout << "Summary: intersections=" << roads.getVertexCount() << " vehicles=" << vehicles.getSize()
              << " queued=" << laneA.getSize() + laneB.getSize() << " pending emergencies=" << emergencies.getSize()
              << " actions=" << history.getSize() << '\n';
}
