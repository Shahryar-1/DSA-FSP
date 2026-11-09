#include "SignalController.h"
#include <iostream>
SignalController::SignalController() : laneCount(0), activeLane(-1),
    remainingTicks(1), nextNormalLane(0), state(RED), emergencyGreen(false) {}
bool SignalController::initialize(int movementCount) {
    if (movementCount < 0 || movementCount > NETWORK_SIZE) { return false; }
    laneCount = movementCount;
    activeLane = -1;
    remainingTicks = 1;
    nextNormalLane = 0;
    state = RED;
    emergencyGreen = false;
    return true;
}
int SignalController::calculateGreenDuration(int queueLength) {
    if (queueLength <= 0) { return 3; }
    if (queueLength >= 5) { return 12; }
    return 3 + queueLength * 2;
}
int SignalController::selectNormalLane(const int* demands) const {
    for (int offset = 0; offset < laneCount; ++offset) {
        int candidate = (nextNormalLane + offset) % laneCount;
        if (demands[candidate] > 0) { return candidate; }
    }
    return -1;
}
void SignalController::beginYellow() {
    state = YELLOW;
    remainingTicks = 2;
    emergencyGreen = false;
}
bool SignalController::update(const int* demands, int count, int emergencyLane) {
    if (count != laneCount || (count > 0 && demands == nullptr)
        || emergencyLane < -1 || emergencyLane >= count) { return false; }
    for (int i = 0; i < count; ++i) {
        if (demands[i] < 0) { return false; }
    }
    if (count == 0) { return true; }
    int requested = emergencyLane;
    if (requested >= 0 && demands[requested] == 0) { requested = -1; }
    if (state == GREEN) {
        // Preemption never switches directly from one green to another.
        if ((requested >= 0 && requested != activeLane)
            || (emergencyGreen && requested != activeLane)) {
            beginYellow();
            return true;
        }
        emergencyGreen = requested == activeLane;
        --remainingTicks;
        if (remainingTicks == 0) {
            if (emergencyGreen) {
                // Continue serving FIFO vehicles ahead of the emergency.
                remainingTicks = calculateGreenDuration(demands[activeLane]);
            } else { beginYellow(); }
        }
        return true;
    }
    if (state == YELLOW) {
        --remainingTicks;
        if (remainingTicks == 0) {
            state = RED;
            activeLane = -1;
            remainingTicks = 1;
        }
        return true;
    }
    if (remainingTicks > 0) { --remainingTicks; }
    if (remainingTicks == 0) {
        int selected = requested >= 0 ? requested : selectNormalLane(demands);
        if (selected >= 0) {
            activeLane = selected;
            state = GREEN;
            remainingTicks = calculateGreenDuration(demands[selected]);
            nextNormalLane = (selected + 1) % laneCount;
            emergencyGreen = requested == selected;
        }
    }
    return true;
}
int SignalController::getGreenLane() const { return state == GREEN ? activeLane : -1; }
int SignalController::getActiveLane() const { return activeLane; }
int SignalController::getRemainingTicks() const { return remainingTicks; }
SignalState SignalController::getState() const { return state; }
SignalState SignalController::getLaneState(int lane) const {
    return lane >= 0 && lane < laneCount && lane == activeLane ? state : RED;
}
bool SignalController::isEmergencyGreen() const { return emergencyGreen; }
void SignalController::display() const {
    const char* name = state == GREEN ? "GREEN" : state == YELLOW ? "YELLOW" : "RED";
    std::cout << "Signal=" << name << " active movement=" << activeLane
              << " remaining=" << remainingTicks << " emergency=" << emergencyGreen << '\n';
}

