#include "demo/Demonstrations.h"
#include "sim/Export.h"
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>

static void printMenu() {
    std::cout << "\n=========== TrafficMind - DSA core ===========\n"
              << " 1. Queue demo (vehicles at a signal)\n"
              << " 2. Emergency heap demo\n"
              << " 3. Min-heap demo\n"
              << " 4. Graph algorithms (BFS, DFS, Dijkstra, A*, critical intersections)\n"
              << " 5. Route recommendation (choose two intersections)\n"
              << " 6. Rush-hour simulation\n"
              << " 7. Accident and rerouting\n"
              << " 8. Emergency priority comparison\n"
              << " 9. Fixed vs smart signals\n"
              << "10. Export JSON for the frontend\n"
              << "11. Run everything\n"
              << "12. Export all scenarios for the frontend (frontend/data)\n"
              << " 0. Exit\n"
              << "Choice: ";
}

int main(int argc, char** argv) {
    if (argc > 1 && std::strcmp(argv[1], "--scenarios") == 0) { runAllScenarios(); return 0; }
    // trafficmind --export-all [folder]       every scenario + scenarios.json (default folder: frontend/data)
    // trafficmind --export <id> [folder]      one scenario folder
    if (argc > 1 && std::strcmp(argv[1], "--export-all") == 0) {
        return demonstrateExportAll(argc > 2 ? argv[2] : "frontend/data") ? 0 : 1;
    }
    if (argc > 2 && std::strcmp(argv[1], "--export") == 0) {
        const ExportSpec* spec = findExportScenario(argv[2]);
        if (spec == nullptr) {
            std::printf("Unknown scenario '%s'. Known scenarios:\n", argv[2]);
            for (int i = 0; i < exportScenarioCount(); ++i) { std::printf("  %s\n", exportScenarioAt(i).id); }
            return 1;
        }
        const char* folder = argc > 3 ? argv[3] : "frontend/data";
        ExportSummary summary;
        if (!exportScenario(*spec, folder, &summary)) { std::printf("Could not write to %s\n", folder); return 1; }
        std::printf("Wrote %s/%s (%d frames)\n", folder, spec->id, summary.frames);
        return 0;
    }
    for (;;) {
        printMenu();
        int choice;
        if (!(std::cin >> choice)) { return 0; }
        switch (choice) {
            case 1: demonstrateQueue(); break;
            case 2: demonstrateEmergencyHeap(); break;
            case 3: demonstrateMinHeap(); break;
            case 4: demonstrateGraphAlgorithms(); break;
            case 5: {
                int source, destination;
                std::cout << "Source and destination intersection numbers (0-19): ";
                if (std::cin >> source >> destination) { demonstrateRouting(source, destination); }
                break;
            }
            case 6: demonstrateRushHour(); break;
            case 7: demonstrateAccident(); break;
            case 8: demonstrateEmergencyPriority(); break;
            case 9: demonstrateSignalComparison(); break;
            case 10: demonstrateExport("output"); break;
            case 11: runAllScenarios(); break;
            case 12: demonstrateExportAll("frontend/data"); break;
            case 0: return 0;
            default: std::cout << "Unknown option.\n";
        }
    }
}
