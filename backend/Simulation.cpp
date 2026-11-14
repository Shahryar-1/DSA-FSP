#include "Simulation.h"
#include <climits>
Simulation::Simulation(TrafficManager& trafficManager) : manager(trafficManager), status(STOPPED), lastError("") {}
bool Simulation::transition(SimulationStatus expected, SimulationStatus next) {
    if (status != expected) { lastError = "Command is not allowed in the current simulation state."; return false; }
    status = next;
    lastError = "";
    return true;
}
bool Simulation::start() { return transition(STOPPED, RUNNING); }
bool Simulation::pause() { return transition(RUNNING, PAUSED); }
bool Simulation::resume() { return transition(PAUSED, RUNNING); }
bool Simulation::stop() {
    if (status == STOPPED) { lastError = "Simulation is already stopped."; return false; }
    status = STOPPED;
    lastError = "";
    return true;
}
void Simulation::reset() { manager.reset(); status = STOPPED; lastError = ""; }
bool Simulation::step() {
    bool result = manager.step();
    lastError = manager.getLastError();
    return result;
}
bool Simulation::advance() {
    if (status != RUNNING) { lastError = "Ordinary ticks require RUNNING status."; return false; }
    return step();
}
bool Simulation::runTicks(int count) {
    if (status != RUNNING) { lastError = "Tick batches require RUNNING status."; return false; }
    if (count < 0 || count > TrafficConfig::MaxRunTicks || count > INT_MAX - getCurrentTick()) {
        lastError = "Tick count is outside the allowed range.";
        return false;
    }
    lastError = "";
    for (int i = 0; i < count; ++i) { if (!step()) { return false; } }
    return true;
}
SimulationStatus Simulation::getStatus() const { return status; }
int Simulation::getCurrentTick() const { return manager.getCurrentTick(); }
const TrafficManager& Simulation::getTrafficManager() const { return manager; }
const char* Simulation::getLastError() const { return lastError; }
