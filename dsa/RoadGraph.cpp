#include "RoadGraph.h"
#include "LinkedQueue.h"
#include <iostream>
#include <climits>
RoadGraph::RoadGraph(int intersectionCount)
    : vertexCount(intersectionCount >= 1 && intersectionCount <= 1024 ? intersectionCount : 6) {
    matrix = new int[vertexCount * vertexCount];
    for (int i = 0; i < vertexCount * vertexCount; ++i) { matrix[i] = 0; }
}
RoadGraph::~RoadGraph() { delete[] matrix; }
bool RoadGraph::validVertex(int vertex) const { return vertex >= 0 && vertex < vertexCount; }
int RoadGraph::getVertexCount() const { return vertexCount; }
bool RoadGraph::addRoad(int from, int to, int weight) {
    if (!validVertex(from) || !validVertex(to) || from == to || weight <= 0) { return false; }
    matrix[from * vertexCount + to] = weight;
    return true;
}
bool RoadGraph::addBidirectionalRoad(int a, int b, int weight) {
    if (!addRoad(a, b, weight)) { return false; }
    return addRoad(b, a, weight);
}
bool RoadGraph::hasRoad(int from, int to) const {
    return validVertex(from) && validVertex(to) && matrix[from * vertexCount + to] > 0;
}
bool RoadGraph::removeRoad(int from, int to) {
    if (!hasRoad(from, to)) { return false; }
    matrix[from * vertexCount + to] = 0;
    return true;
}
bool RoadGraph::getRoadWeight(int from, int to, int& weight) const {
    if (!hasRoad(from, to)) { return false; }
    weight = matrix[from * vertexCount + to];
    return true;
}
void RoadGraph::displayGraph() const {
    std::cout << "Road matrix (row=from, column=to, 0=no road):\n";
    for (int from = 0; from < vertexCount; ++from) {
        for (int to = 0; to < vertexCount; ++to) {
            std::cout << matrix[from * vertexCount + to] << ' ';
        }
        std::cout << '\n';
    }
}
// Traversal: mark on enqueue so each vertex enters the queue once.
bool RoadGraph::bfs(int startVertex, int* outputOrder, int capacity, int& length) const {
    length = 0;
    if (!validVertex(startVertex) || outputOrder == nullptr || capacity < vertexCount) { return false; }
    bool* visited = new bool[vertexCount];
    for (int i = 0; i < vertexCount; ++i) { visited[i] = false; }
    LinkedQueue pending;
    pending.enqueue(startVertex);
    visited[startVertex] = true;
    int current;
    while (pending.dequeue(current)) {
        outputOrder[length++] = current;
        for (int neighbor = 0; neighbor < vertexCount; ++neighbor) {
            if (hasRoad(current, neighbor) && !visited[neighbor]) {
                visited[neighbor] = true;
                pending.enqueue(neighbor);
            }
        }
    }
    delete[] visited;
    return true;
}
bool RoadGraph::dijkstra(int sourceVertex, int destinationVertex, int* outputPath,
                         int capacity, int& pathLength, long long& totalDistance) const {
    pathLength = 0;
    totalDistance = 0;
    if (!validVertex(sourceVertex) || !validVertex(destinationVertex)
        || outputPath == nullptr || capacity < vertexCount) { return false; }
    // A single allocation keeps all algorithm workspace ownership simple.
    // Layout: distances[V], visited flags[V], parents[V].
    long long* workspace = new long long[vertexCount * 3];
    long long* distances = workspace;
    long long* visited = workspace + vertexCount;
    long long* parents = workspace + vertexCount * 2;
    for (int i = 0; i < vertexCount; ++i) {
        distances[i] = LLONG_MAX;
        visited[i] = 0;
        parents[i] = -1;
    }
    distances[sourceVertex] = 0;
    for (int step = 0; step < vertexCount; ++step) {
        int closest = -1;
        // Select the nearest unsettled vertex by a manual linear scan.
        for (int vertex = 0; vertex < vertexCount; ++vertex) {
            if (!visited[vertex] && distances[vertex] != LLONG_MAX
                && (closest == -1 || distances[vertex] < distances[closest])) {
                closest = vertex;
            }
        }
        if (closest == -1) { break; }
        visited[closest] = 1;
        if (closest == destinationVertex) { break; }
        // Relax every outgoing road. With V<=1024 and int weights,
        // every simple path cost fits safely in long long.
        for (int neighbor = 0; neighbor < vertexCount; ++neighbor) {
            int weight = matrix[closest * vertexCount + neighbor];
            if (weight > 0 && !visited[neighbor]) {
                long long candidate = distances[closest] + weight;
                if (candidate < distances[neighbor]) {
                    distances[neighbor] = candidate;
                    parents[neighbor] = closest;
                }
            }
        }
    }
    if (distances[destinationVertex] == LLONG_MAX) {
        delete[] workspace;
        return false;
    }
    totalDistance = distances[destinationVertex];
    // Reconstruct backward using parents, then reverse manually in place.
    int current = destinationVertex;
    while (current != -1) {
        outputPath[pathLength++] = current;
        current = static_cast<int>(parents[current]);
    }
    for (int left = 0, right = pathLength - 1; left < right; ++left, --right) {
        int temporary = outputPath[left];
        outputPath[left] = outputPath[right];
        outputPath[right] = temporary;
    }
    delete[] workspace;
    return true;
}
