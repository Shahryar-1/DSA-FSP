#ifndef TRAFFICMIND_LANE_H
#define TRAFFICMIND_LANE_H
#include "../dsa/LinkedQueue.h"
// A FIFO movement queue. Permission to depart is enforced by TrafficEngine.
class Lane {
private:
    int laneId;
    int intersectionId;
    int nextIntersectionId;
    int capacity;
    LinkedQueue vehicles; // Sole owner of this lane's queued ID nodes.
    long long totalWaitingTime;
public:
    Lane();
    Lane(const Lane&) = delete;
    Lane& operator=(const Lane&) = delete;
    bool initialize(int id, int parent, int next, int maximumCapacity);
    bool addVehicle(int vehicleId);
    bool removeVehicle(int& vehicleId);
    bool peek(int& vehicleId) const;
    bool contains(int vehicleId) const;
    bool copyVehicleIds(int* output, int capacity, int& length) const;
    bool isEmpty() const;
    bool isFull() const;
    int getLength() const;
    int getCapacity() const;
    int getId() const;
    int getIntersectionId() const;
    int getNextIntersectionId() const;
    void clear();
    void resetWaitingStatistics();
    void addWaitingTime(int waitingTime);
    long long getTotalWaitingTime() const;
    double getAverageWaitingTime() const;
    void display() const;
};
#endif
