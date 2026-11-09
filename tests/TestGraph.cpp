#include "../dsa/RoadGraph.h"
#include "TestHelper.h"
#include <climits>
int testGraph() {
    TestResults tests;
    RoadGraph graph(6);
    int path[6];
    int length = 99;
    long long distance = 99;
    int weight = 99;
    tests.check(graph.getVertexCount() == 6, "six intersections");
    tests.check(!graph.getRoadWeight(0, 1, weight) && weight == 99, "absent road preserves weight output");
    tests.check(!graph.addRoad(-1, 1, 2) && !graph.addRoad(0, 6, 2)
                && !graph.addRoad(0, 1, 0) && !graph.addRoad(0, 1, -1) && !graph.addRoad(0, 0, 1), "reject invalid roads and self roads");
    tests.check(!graph.hasRoad(-1, 0) && !graph.removeRoad(0, 6)
                && !graph.addBidirectionalRoad(0, 6, 2) && !graph.hasRoad(0, 1), "invalid operations leave graph unchanged");
    graph.addRoad(0, 1, 4);
    graph.addRoad(0, 2, 1);
    graph.addRoad(2, 1, 2);
    graph.addRoad(1, 3, 1);
    graph.addRoad(2, 3, 7);
    graph.addRoad(3, 4, 3);
    tests.check(graph.hasRoad(0, 1) && !graph.hasRoad(1, 0) && graph.getRoadWeight(0, 1, weight) && weight == 4, "roads directed by default");
    tests.check(graph.bfs(0, path, 6, length) && length == 5 && path[0] == 0 && path[1] == 1
                && path[2] == 2 && path[3] == 3 && path[4] == 4, "BFS ascending neighbor order, disconnected vertex omitted");
    tests.check(graph.bfs(5, path, 6, length) && length == 1 && path[0] == 5, "BFS isolated vertex");
    tests.check(!graph.bfs(-1, path, 6, length) && length == 0
                && !graph.bfs(6, path, 6, length) && !graph.bfs(0, nullptr, 6, length)
                && !graph.bfs(0, path, 5, length), "BFS validates start and output capacity");
    tests.check(graph.dijkstra(0, 4, path, 6, length, distance) && distance == 7 && length == 5
                && path[0] == 0 && path[1] == 2 && path[2] == 1 && path[3] == 3 && path[4] == 4, "minimum weighted multi-intersection path");
    tests.check(graph.dijkstra(0, 2, path, 6, length, distance) && length == 2 && distance == 1, "direct shortest route");
    tests.check(graph.dijkstra(2, 2, path, 6, length, distance) && length == 1 && path[0] == 2 && distance == 0, "source equals destination");
    tests.check(!graph.dijkstra(0, 5, path, 6, length, distance) && length == 0 && distance == 0, "unreachable destination resets outputs");
    tests.check(!graph.dijkstra(-1, 4, path, 6, length, distance)
                && !graph.dijkstra(0, 6, path, 6, length, distance)
                && !graph.dijkstra(0, 4, nullptr, 6, length, distance)
                && !graph.dijkstra(0, 4, path, 5, length, distance), "Dijkstra validates IDs, pointer, capacity");
    tests.check(graph.removeRoad(2, 1) && !graph.removeRoad(2, 1) && !graph.hasRoad(2, 1), "remove road and detect missing road");
    tests.check(graph.dijkstra(0, 4, path, 6, length, distance) && distance == 8, "route recalculates after removal");
    tests.check(graph.addRoad(0, 1, 2) && graph.getRoadWeight(0, 1, weight) && weight == 2, "replace road weight");
    tests.check(graph.addBidirectionalRoad(4, 5, 2) && graph.hasRoad(4, 5) && graph.hasRoad(5, 4), "explicit bidirectional road");
    graph.addRoad(4, 0, 9);
    tests.check(graph.bfs(0, path, 6, length) && length == 6, "BFS handles cycles without duplicate visits");
    tests.check(graph.removeRoad(4, 5) && graph.hasRoad(5, 4), "removal affects only requested direction");
    RoadGraph largeCosts(3);
    largeCosts.addRoad(0, 1, INT_MAX);
    largeCosts.addRoad(1, 2, INT_MAX);
    tests.check(largeCosts.dijkstra(0, 2, path, 6, length, distance) && distance == 2LL * INT_MAX, "route cost exceeds int safely");
    RoadGraph fallback(0);
    RoadGraph tooLarge(1025);
    RoadGraph single(1);
    tests.check(fallback.getVertexCount() == 6 && tooLarge.getVertexCount() == 6
                && single.bfs(0, path, 6, length) && length == 1, "configured graph size boundaries");
    return tests.finish();
}
#ifndef TRAFFICMIND_ALL_TESTS
int main() { return testGraph(); }
#endif
