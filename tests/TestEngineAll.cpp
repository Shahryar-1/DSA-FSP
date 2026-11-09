#include <iostream>
int testVehicle();
int testLane();
int testIntersection();
int testSignalController();
int testEmergencyManager();
int testTrafficEngine();
int testTrafficIntegration();
int main() {
    int failures = 0;
    failures += testVehicle();
    failures += testLane();
    failures += testIntersection();
    failures += testSignalController();
    failures += testEmergencyManager();
    failures += testTrafficEngine();
    failures += testTrafficIntegration();
    std::cout << "Module 2 suite: " << failures << " failed checks\n";
    return failures == 0 ? 0 : 1;
}
