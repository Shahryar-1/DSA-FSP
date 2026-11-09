#ifndef TRAFFICMIND_SIGNAL_CONTROLLER_H
#define TRAFFICMIND_SIGNAL_CONTROLLER_H
#include "EngineConfig.h"
enum SignalState { RED, YELLOW, GREEN };
// Only one logical movement can be green. Every switch uses yellow + all-red.
class SignalController {
private:
    int laneCount;
    int activeLane;
    int remainingTicks;
    int nextNormalLane; // Round-robin cursor advanced on every green grant.
    SignalState state;
    bool emergencyGreen;
    int selectNormalLane(const int* demands) const;
    void beginYellow();
public:
    SignalController();
    bool initialize(int movementCount);
    static int calculateGreenDuration(int queueLength);
    bool update(const int* demands, int count, int emergencyLane = -1);
    int getGreenLane() const;
    int getActiveLane() const;
    int getRemainingTicks() const;
    SignalState getState() const;
    SignalState getLaneState(int lane) const;
    bool isEmergencyGreen() const;
    void display() const;
};
#endif

