#ifndef TRAFFICMIND_SIMULATION_H
#define TRAFFICMIND_SIMULATION_H
#include "TrafficManager.h"
enum SimulationStatus { STOPPED, RUNNING, PAUSED };
class Simulation {
private:
    TrafficManager& manager; // Borrowed; owner must outlive this controller.
    SimulationStatus status;
    const char* lastError;
    bool transition(SimulationStatus expected, SimulationStatus next);
public:
    explicit Simulation(TrafficManager& trafficManager);
    Simulation(const Simulation&) = delete;
    Simulation& operator=(const Simulation&) = delete;
    bool start();
    bool pause();
    bool resume();
    bool stop();
    void reset();
    bool step(); // Manual step in any state; leaves lifecycle status unchanged.
    bool advance(); // Frontend-driven ordinary tick: RUNNING only.
    bool runTicks(int count); // RUNNING only, bounded synchronous batch.
    SimulationStatus getStatus() const;
    int getCurrentTick() const;
    const TrafficManager& getTrafficManager() const;
    const char* getLastError() const;
};
#endif
