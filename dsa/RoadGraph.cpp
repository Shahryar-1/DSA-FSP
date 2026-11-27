#include "RoadGraph.h"
#include "LinkedQueue.h"
#include "MinHeap.h"
#include <cstdio>
#include <cstring>
#include <cmath>

RoadGraph::RoadGraph(int intersectionCount)
    : vertexCount(intersectionCount >= 1 && intersectionCount <= MAX_NODES ? intersectionCount : 6),
      roadCount(0), roadCapacity(16) {
    nodes = new NodeInfo[vertexCount];
    roads = new Road[roadCapacity];
    headOut = new int[vertexCount]; tailOut = new int[vertexCount];
    headIn = new int[vertexCount];  tailIn = new int[vertexCount];
    for (int v = 0; v < vertexCount; ++v) {
        std::snprintf(nodes[v].name, sizeof(nodes[v].name), "Node %d", v);
        nodes[v].x = 0; nodes[v].y = 0; nodes[v].type = JUNCTION;
        headOut[v] = tailOut[v] = headIn[v] = tailIn[v] = -1;
    }
}
RoadGraph::~RoadGraph() {
    delete[] nodes; delete[] roads;
    delete[] headOut; delete[] tailOut; delete[] headIn; delete[] tailIn;
}
bool RoadGraph::validVertex(int v) const { return v >= 0 && v < vertexCount; }
bool RoadGraph::validRoad(int id) const { return id >= 0 && id < roadCount; }
int RoadGraph::getVertexCount() const { return vertexCount; }
int RoadGraph::getRoadCount() const { return roadCount; }

bool RoadGraph::setNode(int v, const char* name, int x, int y, NodeType type) {
    if (!validVertex(v) || name == nullptr) { return false; }
    std::strncpy(nodes[v].name, name, sizeof(nodes[v].name) - 1);
    nodes[v].name[sizeof(nodes[v].name) - 1] = '\0';
    nodes[v].x = x; nodes[v].y = y; nodes[v].type = type;
    return true;
}
const NodeInfo* RoadGraph::getNode(int v) const { return validVertex(v) ? &nodes[v] : nullptr; }

bool RoadGraph::growRoads() {
    if (roadCapacity >= MAX_ROADS) { return false; }
    int newCapacity = roadCapacity * 2 > MAX_ROADS ? MAX_ROADS : roadCapacity * 2;
    Road* expanded = new Road[newCapacity];
    for (int i = 0; i < roadCount; ++i) { expanded[i] = roads[i]; }
    delete[] roads;
    roads = expanded;
    roadCapacity = newCapacity;
    return true;
}

int RoadGraph::addRoad(int from, int to, int length, int speedLimit, int capacity) {
    if (!validVertex(from) || !validVertex(to) || from == to || length <= 0 || speedLimit <= 0 || capacity <= 0) {
        return -1;
    }
    int existing = findRoad(from, to);
    if (existing != -1) { // update in place; keep id and load
        roads[existing].length = length;
        roads[existing].speedLimit = speedLimit;
        roads[existing].capacity = capacity;
        return existing;
    }
    if (roadCount == roadCapacity && !growRoads()) { return -1; }
    int id = roadCount++;
    Road& r = roads[id];
    r.id = id; r.from = from; r.to = to;
    r.length = length; r.speedLimit = speedLimit; r.capacity = capacity;
    r.vehicles = 0; r.closed = false; r.nextOut = -1; r.nextIn = -1;
    if (headOut[from] == -1) { headOut[from] = id; } else { roads[tailOut[from]].nextOut = id; }
    tailOut[from] = id;
    if (headIn[to] == -1) { headIn[to] = id; } else { roads[tailIn[to]].nextIn = id; }
    tailIn[to] = id;
    return id;
}
bool RoadGraph::addTwoWayRoad(int a, int b, int length, int speedLimit, int capacity, int* idAB, int* idBA) {
    int ab = addRoad(a, b, length, speedLimit, capacity);
    if (ab == -1) { return false; }
    int ba = addRoad(b, a, length, speedLimit, capacity);
    if (ba == -1) { return false; }
    if (idAB) { *idAB = ab; }
    if (idBA) { *idBA = ba; }
    return true;
}
int RoadGraph::findRoad(int from, int to) const {
    if (!validVertex(from) || !validVertex(to)) { return -1; }
    for (int r = headOut[from]; r != -1; r = roads[r].nextOut) {
        if (roads[r].to == to) { return r; }
    }
    return -1;
}
Road* RoadGraph::roadAt(int id) { return validRoad(id) ? &roads[id] : nullptr; }
const Road* RoadGraph::roadAt(int id) const { return validRoad(id) ? &roads[id] : nullptr; }
int RoadGraph::firstOutRoad(int v) const { return validVertex(v) ? headOut[v] : -1; }
int RoadGraph::firstInRoad(int v) const { return validVertex(v) ? headIn[v] : -1; }

// ------------------------------------------------------------- traffic state
bool RoadGraph::setClosed(int roadId, bool closed) {
    if (!validRoad(roadId)) { return false; }
    roads[roadId].closed = closed;
    return true;
}
bool RoadGraph::changeLoad(int roadId, int delta) {
    if (!validRoad(roadId)) { return false; }
    roads[roadId].vehicles += delta;
    if (roads[roadId].vehicles < 0) { roads[roadId].vehicles = 0; }
    return true;
}
int RoadGraph::freeFlowDeci(int roadId) const {
    if (!validRoad(roadId)) { return 1; }
    const Road& r = roads[roadId];
    long long deci = ((long long)r.length * 36 + r.speedLimit - 1) / r.speedLimit; // metres / (km/h / 3.6) * 10
    return deci < 1 ? 1 : (int)deci;
}
double RoadGraph::loadRatio(int roadId) const {
    if (!validRoad(roadId)) { return 0.0; }
    return (double)roads[roadId].vehicles / (double)roads[roadId].capacity;
}
int RoadGraph::travelTimeDeci(int roadId) const {
    double ratio = loadRatio(roadId);
    if (ratio > 3.0) { ratio = 3.0; }
    double squared = ratio * ratio;
    double factor = 1.0 + 0.15 * squared * squared; // BPR function
    return (int)(freeFlowDeci(roadId) * factor + 0.5);
}
CongestionLevel RoadGraph::congestionLevel(int roadId) const {
    double ratio = loadRatio(roadId);
    if (ratio < 0.4) { return FREE_FLOW; }
    if (ratio < 0.75) { return MODERATE; }
    if (ratio < 1.0) { return HEAVY; }
    return JAMMED;
}

// --------------------------------------------------------------- BFS and DFS
bool RoadGraph::bfs(int start, int* order, int capacity, int& length) const {
    length = 0;
    if (!validVertex(start) || order == nullptr || capacity < vertexCount) { return false; }
    bool visited[MAX_NODES] = {false};
    LinkedQueue pending;
    visited[start] = true;
    pending.enqueue(start);
    int current;
    while (pending.dequeue(current)) {
        order[length++] = current;
        for (int r = headOut[current]; r != -1; r = roads[r].nextOut) {
            if (roads[r].closed || visited[roads[r].to]) { continue; }
            visited[roads[r].to] = true;
            pending.enqueue(roads[r].to);
        }
    }
    return true;
}
bool RoadGraph::bfsPath(int source, int target, RouteResult& out) const {
    out.nodeCount = 0; out.cost = 0;
    if (!validVertex(source) || !validVertex(target)) { return false; }
    int parentRoad[MAX_NODES];
    bool visited[MAX_NODES] = {false};
    for (int i = 0; i < vertexCount; ++i) { parentRoad[i] = -1; }
    LinkedQueue pending;
    visited[source] = true;
    pending.enqueue(source);
    int current;
    while (pending.dequeue(current)) {
        if (current == target) { break; }
        for (int r = headOut[current]; r != -1; r = roads[r].nextOut) {
            int next = roads[r].to;
            if (roads[r].closed || visited[next]) { continue; }
            visited[next] = true;
            parentRoad[next] = r;
            pending.enqueue(next);
        }
    }
    if (!visited[target]) { return false; }
    buildRoute(source, target, parentRoad, 0, out);
    out.cost = out.nodeCount - 1; // number of roads (hops)
    return true;
}
void RoadGraph::dfsVisit(int v, bool* visited, int* order, int& length) const {
    visited[v] = true;
    order[length++] = v;
    for (int r = headOut[v]; r != -1; r = roads[r].nextOut) {
        if (!roads[r].closed && !visited[roads[r].to]) { dfsVisit(roads[r].to, visited, order, length); }
    }
}
bool RoadGraph::dfs(int start, int* order, int capacity, int& length) const {
    length = 0;
    if (!validVertex(start) || order == nullptr || capacity < vertexCount) { return false; }
    bool visited[MAX_NODES] = {false};
    dfsVisit(start, visited, order, length);
    return true;
}
// Tarjan's articulation-point algorithm on the undirected view of the open roads.
void RoadGraph::apVisit(int u, int parent, int& timer, int* disc, int* low, bool* isCut) const {
    disc[u] = low[u] = ++timer;
    int children = 0;
    for (int pass = 0; pass < 2; ++pass) {
        for (int r = (pass == 0 ? headOut[u] : headIn[u]); r != -1; r = (pass == 0 ? roads[r].nextOut : roads[r].nextIn)) {
            if (roads[r].closed) { continue; }
            int w = (pass == 0) ? roads[r].to : roads[r].from;
            if (disc[w] == 0) {
                ++children;
                apVisit(w, u, timer, disc, low, isCut);
                if (low[w] < low[u]) { low[u] = low[w]; }
                if (parent != -1 && low[w] >= disc[u]) { isCut[u] = true; }
            } else if (w != parent && disc[w] < low[u]) {
                low[u] = disc[w];
            }
        }
    }
    if (parent == -1 && children > 1) { isCut[u] = true; }
}
bool RoadGraph::articulationPoints(int* out, int capacity, int& count) const {
    count = 0;
    if (out == nullptr || capacity < vertexCount) { return false; }
    int disc[MAX_NODES] = {0}, low[MAX_NODES] = {0};
    bool isCut[MAX_NODES] = {false};
    int timer = 0;
    for (int v = 0; v < vertexCount; ++v) {
        if (disc[v] == 0) { apVisit(v, -1, timer, disc, low, isCut); }
    }
    for (int v = 0; v < vertexCount; ++v) { if (isCut[v]) { out[count++] = v; } }
    return true;
}
int RoadGraph::connectedComponents() const {
    bool visited[MAX_NODES] = {false};
    int components = 0;
    for (int s = 0; s < vertexCount; ++s) {
        if (visited[s]) { continue; }
        ++components;
        LinkedQueue pending;
        visited[s] = true;
        pending.enqueue(s);
        int current;
        while (pending.dequeue(current)) {
            for (int pass = 0; pass < 2; ++pass) {
                for (int r = (pass == 0 ? headOut[current] : headIn[current]); r != -1;
                     r = (pass == 0 ? roads[r].nextOut : roads[r].nextIn)) {
                    if (roads[r].closed) { continue; }
                    int w = (pass == 0) ? roads[r].to : roads[r].from;
                    if (!visited[w]) { visited[w] = true; pending.enqueue(w); }
                }
            }
        }
    }
    return components;
}

// ------------------------------------------------------------- shortest paths
long long RoadGraph::edgeCost(int roadId, CostMode mode, const int* penaltyPct) const {
    long long base = (mode == COST_TIME) ? travelTimeDeci(roadId) : roads[roadId].length;
    if (penaltyPct != nullptr) { base = base * (100 + penaltyPct[roadId]) / 100; }
    return base < 1 ? 1 : base;
}
// Dijkstra with a binary min-heap (lazy deletion): O((V + E) log V).
bool RoadGraph::dijkstraCore(int source, int stopAt, CostMode mode, const int* penaltyPct,
                             long long* dist, int* parentRoad, int* settled) const {
    if (!validVertex(source) || dist == nullptr || parentRoad == nullptr) { return false; }
    for (int v = 0; v < vertexCount; ++v) { dist[v] = GRAPH_INFINITY; parentRoad[v] = -1; }
    int settledCount = 0;
    MinHeap frontier(vertexCount * 2);
    dist[source] = 0;
    frontier.push(0, source);
    HeapItem item;
    while (frontier.pop(item)) {
        int u = item.id;
        if (item.key > dist[u]) { continue; } // stale entry
        ++settledCount;
        if (u == stopAt) { break; }
        for (int r = headOut[u]; r != -1; r = roads[r].nextOut) {
            if (roads[r].closed) { continue; }
            int w = roads[r].to;
            long long candidate = dist[u] + edgeCost(r, mode, penaltyPct);
            if (candidate < dist[w]) {
                dist[w] = candidate;
                parentRoad[w] = r;
                frontier.push(candidate, w);
            }
        }
    }
    if (settled) { *settled = settledCount; }
    return true;
}
bool RoadGraph::dijkstraAll(int source, CostMode mode, const int* penaltyPct, long long* dist, int* parentRoad) const {
    return dijkstraCore(source, -1, mode, penaltyPct, dist, parentRoad, 0);
}
void RoadGraph::buildRoute(int source, int target, const int* parentRoad, long long cost, RouteResult& out) const {
    int reversedNodes[MAX_NODES], reversedRoads[MAX_NODES];
    int count = 0, current = target;
    reversedNodes[count++] = current;
    while (current != source) {
        int r = parentRoad[current];
        reversedRoads[count - 1] = r;
        current = roads[r].from;
        reversedNodes[count++] = current;
    }
    out.nodeCount = count;
    for (int i = 0; i < count; ++i) { out.nodes[i] = reversedNodes[count - 1 - i]; }
    for (int i = 0; i + 1 < count; ++i) { out.roads[i] = reversedRoads[count - 2 - i]; }
    out.cost = cost;
}
bool RoadGraph::shortestPath(int source, int target, CostMode mode, RouteResult& out,
                             const int* penaltyPct, int* settledCount) const {
    out.nodeCount = 0; out.cost = 0;
    if (settledCount) { *settledCount = 0; }
    if (!validVertex(source) || !validVertex(target)) { return false; }
    long long dist[MAX_NODES];
    int parentRoad[MAX_NODES];
    if (!dijkstraCore(source, target, mode, penaltyPct, dist, parentRoad, settledCount)) { return false; }
    if (dist[target] >= GRAPH_INFINITY) { return false; }
    buildRoute(source, target, parentRoad, dist[target], out);
    return true;
}
// A*: the heuristic is straight-line distance (divided by the fastest speed limit for time).
bool RoadGraph::aStar(int source, int target, CostMode mode, RouteResult& out, int* expandedCount) const {
    out.nodeCount = 0; out.cost = 0;
    if (expandedCount) { *expandedCount = 0; }
    if (!validVertex(source) || !validVertex(target)) { return false; }
    int maxSpeed = 1;
    for (int i = 0; i < roadCount; ++i) { if (roads[i].speedLimit > maxSpeed) { maxSpeed = roads[i].speedLimit; } }
    long long dist[MAX_NODES];
    int parentRoad[MAX_NODES];
    for (int v = 0; v < vertexCount; ++v) { dist[v] = GRAPH_INFINITY; parentRoad[v] = -1; }
    int expanded = 0;
    MinHeap frontier(vertexCount * 2);
    dist[source] = 0;
    frontier.push(0, source);
    HeapItem item;
    while (frontier.pop(item)) {
        int u = item.id;
        double dxu = nodes[u].x - nodes[target].x, dyu = nodes[u].y - nodes[target].y;
        double metres = std::sqrt(dxu * dxu + dyu * dyu);
        long long hU = (mode == COST_TIME) ? (long long)(metres * 36.0 / maxSpeed) : (long long)metres;
        if (item.key > dist[u] + hU) { continue; } // stale entry
        ++expanded;
        if (u == target) { break; }
        for (int r = headOut[u]; r != -1; r = roads[r].nextOut) {
            if (roads[r].closed) { continue; }
            int w = roads[r].to;
            long long candidate = dist[u] + edgeCost(r, mode, 0);
            if (candidate < dist[w]) {
                dist[w] = candidate;
                parentRoad[w] = r;
                double dxw = nodes[w].x - nodes[target].x, dyw = nodes[w].y - nodes[target].y;
                double metresW = std::sqrt(dxw * dxw + dyw * dyw);
                long long hW = (mode == COST_TIME) ? (long long)(metresW * 36.0 / maxSpeed) : (long long)metresW;
                frontier.push(candidate + hW, w);
            }
        }
    }
    if (expandedCount) { *expandedCount = expanded; }
    if (dist[target] >= GRAPH_INFINITY) { return false; }
    buildRoute(source, target, parentRoad, dist[target], out);
    return true;
}
long long RoadGraph::routeCost(const RouteResult& route, CostMode mode) const {
    long long total = 0;
    for (int i = 0; i + 1 < route.nodeCount; ++i) { total += edgeCost(route.roads[i], mode, 0); }
    return total;
}
// Penalty method: after each route, make its roads more expensive and search again.
int RoadGraph::alternativeRoutes(int source, int target, int k, RouteResult* out) const {
    if (out == nullptr || k <= 0 || !validVertex(source) || !validVertex(target)) { return 0; }
    int* penalty = new int[roadCount > 0 ? roadCount : 1];
    for (int i = 0; i < roadCount; ++i) { penalty[i] = 0; }
    int found = 0;
    for (int attempt = 0; attempt < k * 4 && found < k; ++attempt) {
        RouteResult candidate;
        if (!shortestPath(source, target, COST_TIME, candidate, penalty, 0)) { break; }
        bool duplicate = false;
        for (int i = 0; i < found && !duplicate; ++i) {
            if (out[i].nodeCount != candidate.nodeCount) { continue; }
            bool same = true;
            for (int j = 0; j < candidate.nodeCount; ++j) { if (out[i].nodes[j] != candidate.nodes[j]) { same = false; break; } }
            duplicate = same;
        }
        if (!duplicate) {
            candidate.cost = routeCost(candidate, COST_TIME); // report the real, unpenalised time
            out[found++] = candidate;
        }
        for (int j = 0; j + 1 < candidate.nodeCount; ++j) { penalty[candidate.roads[j]] += 60; }
    }
    delete[] penalty;
    return found;
}
