#include <iostream>
int testTrafficManager();
int testSimulation();
int testAnalytics();
int testSerializer();
int testApiIntegration();
int main() {
    int failures = testTrafficManager() + testSimulation() + testAnalytics() + testSerializer() + testApiIntegration();
    std::cout << "Module 3 suite: " << failures << " failed checks\n";
    return failures == 0 ? 0 : 1;
}
