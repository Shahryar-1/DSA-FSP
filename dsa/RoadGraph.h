#ifndef TRAFFICMIND_ROAD_GRAPH_H
#define TRAFFICMIND_ROAD_GRAPH_H
#include "VehicleData.h"
static const int MAX_NODES = 64;
static const int MAX_ROADS = 1024;
static const long long GRAPH_INFINITY = 4000000000000000000LL;

struct NodeInfo {
    char name[32];
    int x; // metres, used for A* and the frontend
    int y;
    NodeType type;
};

// One directed road. Roads are stored in one array and linked into per-vertex
// adjacency lists through nextOut / nextIn (an intrusive linked adjacency list).
struct Road {
    int id;
    int from;
    int to;
    int length;    // metres
    int speedLimit; // km/h
    int capacity;  // vehicles it can hold before it counts as full
    int vehicles;  // current load (on the road plus queued at its end)
    bool closed;
    int nextOut;   // next road leaving the same 'from' vertex, -1 at the end
    int nextIn;    // next road entering the same 'to' vertex, -1 at the end
};

struct RouteResult {
    int nodes[MAX_NODES]; // intersections in order, nodes[0] is the source
    int roads[MAX_NODES]; // roads[i] joins nodes[i] to nodes[i + 1]
    int nodeCount;        // 0 when no route exists
    long long cost;       // deci-seconds (COST_TIME) or metres (COST_DISTANCE)
};

enum CostMode { COST_TIME, COST_DISTANCE };

class RoadGraph {
private:
    NodeInfo* nodes;
    int vertexCount;
    Road* roads;
    int roadCount;
    int roadCapacity;
    int* headOut; int* tailOut; // adjacency list of outgoing roads per vertex
    int* headIn; int* tailIn;   // adjacency list of incoming roads per vertex
    bool validVertex(int v) const;
    bool validRoad(int id) const;
    bool growRoads();
    long long edgeCost(int roadId, CostMode mode, const int* penaltyPct) const;
    bool dijkstraCore(int source, int stopAt, CostMode mode, const int* penaltyPct,
                      long long* dist, int* parentRoad, int* settled) const;
    void buildRoute(int source, int target, const int* parentRoad, long long cost, RouteResult& out) const;
    void dfsVisit(int v, bool* visited, int* order, int& length) const;
    void apVisit(int u, int parent, int& timer, int* disc, int* low, bool* isCut) const;
public:
    explicit RoadGraph(int intersectionCount = 6); // 1..MAX_NODES, otherwise 6
    ~RoadGraph();
    RoadGraph(const RoadGraph&) = delete;
    RoadGraph& operator=(const RoadGraph&) = delete;

    // ---- construction and access
    int getVertexCount() const;
    int getRoadCount() const;
    bool setNode(int v, const char* name, int x, int y, NodeType type);
    const NodeInfo* getNode(int v) const;
    int addRoad(int from, int to, int length, int speedLimit, int capacity); // road id or -1; re-adding updates it
    bool addTwoWayRoad(int a, int b, int length, int speedLimit, int capacity, int* idAB = 0, int* idBA = 0);
    int findRoad(int from, int to) const; // -1 when absent
    Road* roadAt(int id);
    const Road* roadAt(int id) const;
    int firstOutRoad(int v) const;  // head of v's outgoing list, -1 if none
    int firstInRoad(int v) const;   // head of v's incoming list, -1 if none

    // ---- traffic state
    bool setClosed(int roadId, bool closed);
    bool changeLoad(int roadId, int delta);      // never lets the load drop below 0
    int freeFlowDeci(int roadId) const;          // deci-seconds at the speed limit
    double loadRatio(int roadId) const;          // vehicles / capacity
    int travelTimeDeci(int roadId) const;        // BPR: t0 * (1 + 0.15 * ratio^4)
    CongestionLevel congestionLevel(int roadId) const;

    // ---- BFS / DFS (open roads only)
    bool bfs(int start, int* order, int capacity, int& length) const;
    bool bfsPath(int source, int target, RouteResult& out) const; // fewest intersections
    bool dfs(int start, int* order, int capacity, int& length) const;
    bool articulationPoints(int* out, int capacity, int& count) const; // critical intersections
    int connectedComponents() const;                                   // ignoring road direction

    // ---- shortest paths
    bool dijkstraAll(int source, CostMode mode, const int* penaltyPct, long long* dist, int* parentRoad) const;
    bool shortestPath(int source, int target, CostMode mode, RouteResult& out,
                      const int* penaltyPct = 0, int* settledCount = 0) const;
    bool aStar(int source, int target, CostMode mode, RouteResult& out, int* expandedCount = 0) const;
    int alternativeRoutes(int source, int target, int k, RouteResult* out) const; // penalty method
    long long routeCost(const RouteResult& route, CostMode mode) const;
};
#endif
