#include "demo/Demonstrations.h"
#include "demo/TrafficSimulationDemo.h"
#include "backend/ApiServer.h"
#include <iostream>
#include <cstring>
#include <climits>
#include <exception>
using namespace std;
int main(int argc, char* argv[]) {
    if (argc == 2 && std::strcmp(argv[1], "--server") == 0) {
        try {
            ApiServer server;
            return server.run() ? 0 : 1;
        } catch (const std::exception& error) {
            cerr << "Backend startup failed: " << error.what() << '\n';
            return 1;
        }
    }
    if (argc == 2 && std::strcmp(argv[1], "--all") == 0) {
        demonstrateQueue();
        demonstrateHeap();
        demonstrateStack();
        demonstrateHashTable();
        demonstrateGraph();
        demonstrateIntegration();
        demonstrateTrafficSimulation();
        return 0;
    }
    if (argc == 2 && std::strcmp(argv[1], "--simulation") == 0) {
        demonstrateTrafficSimulation();
        return 0;
    }
    if (argc != 1 && !(argc == 2 && std::strcmp(argv[1], "--console") == 0)) {
        cerr << "Usage: trafficmind [--console | --all | --simulation | --server]\n";
        return 1;
    }
    while (true) {
        cout << "\nTrafficMind Modules 1 and 2\n1 Queue\n2 Emergency heap\n3 Action stack\n"
                     "4 Vehicle hash table\n5 Road graph\n6 Integration\n7 Traffic Simulation Engine\n0 Exit\nChoice: ";
        int choice;
        if (!(cin >> choice)) {
            if (cin.eof()) { return 0; }
            cin.clear();
            cin.ignore(INT_MAX, '\n');
            cout << "Please enter a menu number.\n";
            continue;
        }
        switch (choice) {
            case 0: return 0;
            case 1: demonstrateQueue(); break;
            case 2: demonstrateHeap(); break;
            case 3: demonstrateStack(); break;
            case 4: demonstrateHashTable(); break;
            case 5: demonstrateGraph(); break;
            case 6: demonstrateIntegration(); break;
            case 7: demonstrateTrafficSimulation(); break;
            default:cout << "Choose a number from 0 to 7.\n";
        }
    }
}

