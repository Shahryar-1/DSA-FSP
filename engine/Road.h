#ifndef TRAFFICMIND_ROAD_H
#define TRAFFICMIND_ROAD_H
// Configuration only. RoadGraph owns the actual weighted network.
struct Road {
    int from;
    int to;
    int travelTicks;
};
#endif
