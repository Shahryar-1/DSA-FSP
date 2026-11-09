#ifndef TRAFFICMIND_ROAD_GRAPH_H
#define TRAFFICMIND_ROAD_GRAPH_H
// Small directed road network. Positive weights; no self roads.
class RoadGraph {
private:
    int* matrix; // Owned flat V*V adjacency matrix; zero means absent road.
    int vertexCount;
    bool validVertex(int vertex) const;
public:
    // Supports 1..1024 intersections; invalid sizes use six intersections.
    explicit RoadGraph(int intersectionCount = 6);
    ~RoadGraph();
    RoadGraph(const RoadGraph&) = delete;
    RoadGraph& operator=(const RoadGraph&) = delete;
    int getVertexCount() const;
    bool addRoad(int from, int to, int weight); // O(1), replaces existing weight.
    bool addBidirectionalRoad(int a, int b, int weight); // O(1)
    bool removeRoad(int from, int to); // O(1), false if absent.
    bool hasRoad(int from, int to) const; // O(1)
    bool getRoadWeight(int from, int to, int& weight) const; // O(1)
    void displayGraph() const; // O(V^2)
    // Caller supplies at least getVertexCount() ints; false resets length to 0.
    // Visits only vertices reachable from start, in ascending neighbor order.
    bool bfs(int startVertex, int* outputOrder, int capacity, int& length) const; // O(V^2)
    // Same capacity rule. Failure resets length and distance to zero.
    // Read outputs only on success. source==destination returns [source], cost 0.
    bool dijkstra(int sourceVertex, int destinationVertex, int* outputPath,
                  int capacity, int& pathLength, long long& totalDistance) const; // O(V^2)
};
#endif
