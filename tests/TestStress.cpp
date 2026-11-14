#include "../backend/StateSerializer.h"
#include <iostream>
#include <fstream>
#include <climits>
static unsigned rng = 1234567;
static unsigned nextRandom() { rng = rng * 1664525u + 1013904223u; return rng; }
static int failures = 0;
static void check(bool ok, const char* label) {
    std::cout << (ok ? "PASS: " : "FAIL: ") << label << '\n';
    if (!ok) ++failures;
}
int main() {
    TrafficEngine order;
    int id;
    order.generateVehicle(NORMAL,0,3,id);
    order.generateVehicle(NORMAL,1,0,id);
    order.runTicks(3);
    order.generateVehicle(NORMAL,1,3,id);
    order.generateVehicle(NORMAL,1,3,id);
    order.stepSimulation();
    std::string lanes = StateSerializer::intersections(order);
    check(lanes.find("\"frontVehicleId\":3,\"vehicleIds\":[1,3,4]") != std::string::npos,
          "confirmed sorted-membership snapshot [1,3,4] with FIFO head 3");
    int departed[3] = {}, count = 0;
    for (int t=0;t<40;++t) {
        bool waiting[5] = {};
        for (int v=1;v<=4;++v) waiting[v] = order.getVehicle(v)->getStatus()==WAITING
            && order.getVehicle(v)->getCurrentIntersection()==1;
        order.stepSimulation();
        for (int v=1;v<=4;++v) if (waiting[v] && order.getVehicle(v)->getStatus()==TRAVELLING && count<3) departed[count++]=v;
    }
    check(count==3 && departed[0]==3 && departed[1]==4 && departed[2]==1,
          "actual subsequent FIFO departures are [3,4,1]");
    bool stress=true, replay=true, finish=true;
    long long ticks=0;
    for(int scenario=0;scenario<80;++scenario) {
        int capacity=1+static_cast<int>(nextRandom()%10);
        TrafficManager left(capacity),right(capacity); Simulation a(left),b(right);
        for(int t=0;t<180;++t) {
            for(int attempt=0;attempt<3;++attempt) {
                VehicleType type=static_cast<VehicleType>(nextRandom()%3);
                int from=static_cast<int>(nextRandom()%4),to=static_cast<int>(nextRandom()%4);
                int x=-1,y=-1;
                bool one=left.addVehicle(type,from,to,x),two=right.addVehicle(type,from,to,y);
                if(one!=two || x!=y) replay=false;
            }
            if(!a.step() || !b.step()) stress=false;
            if(!left.getTrafficEngine().validateState() || !right.getTrafficEngine().validateState()) stress=false;
            if(StateSerializer::state(a)!=StateSerializer::state(b)) replay=false;
            ++ticks;
        }
        for(int t=0;t<600;++t) {
            a.step();
            if(!left.getTrafficEngine().validateState()) stress=false;
            ++ticks;
        }
        if(left.getTrafficEngine().getTotalGenerated()!=left.getTrafficEngine().getCompletedCount()) finish=false;
        a.reset(); b.reset(); if(StateSerializer::state(a)!=StateSerializer::state(b)) replay=false;
    }
    check(stress,"80 mixed-load scenarios: conservation, membership and safety across 62400 primary-engine ticks");
    check(replay,"80 scenarios: identical full snapshots at each of 180 input ticks and after reset");
    check(finish,"all accepted vehicles complete after arrivals stop in all 80 scenarios");
    bool shortest=true,breadth=true;
    for(int scenario=0;scenario<100;++scenario) {
        const int n=8; RoadGraph graph(n); int weights[n][n]={};
        for(int i=0;i<n;++i) for(int j=0;j<n;++j) if(i!=j && nextRandom()%3==0) {
            weights[i][j]=1+static_cast<int>(nextRandom()%100); graph.addRoad(i,j,weights[i][j]);
        }
        for(int source=0;source<n;++source) {
            long long dist[n]; for(int i=0;i<n;++i) dist[i]=LLONG_MAX; dist[source]=0;
            for(int pass=0;pass<n-1;++pass) for(int u=0;u<n;++u) for(int v=0;v<n;++v)
                if(weights[u][v] && dist[u]!=LLONG_MAX && dist[u]+weights[u][v]<dist[v]) dist[v]=dist[u]+weights[u][v];
            int order[n],size; if(!graph.bfs(source,order,n,size)) breadth=false;
            bool seen[n]={};
            for(int i=0;i<size;++i) { if(order[i]<0 || order[i]>=n || seen[order[i]]) breadth=false; else seen[order[i]]=true; }
            for(int target=0;target<n;++target) {
                if(seen[target]!=(dist[target]!=LLONG_MAX)) breadth=false;
                int path[n],length; long long cost; bool found=graph.dijkstra(source,target,path,n,length,cost);
                if(found!=(dist[target]!=LLONG_MAX)) shortest=false;
                if(found) {
                    long long sum=0; if(length<1 || length>n || path[0]!=source || path[length-1]!=target || cost!=dist[target]) shortest=false;
                    for(int j=1;j<length;++j) { if(weights[path[j-1]][path[j]]==0) shortest=false; sum+=weights[path[j-1]][path[j]]; }
                    if(sum!=cost) shortest=false;
                }
            }
        }
    }
    check(shortest,"6400 Dijkstra source/target queries match independent Bellman-Ford costs and valid reconstructed paths");
    check(breadth,"800 BFS traversals have unique vertices and exactly the reachable set");
    std::cout << "Stress regression failures=" << failures << ", primary ticks=" << ticks << '\n';
    return failures ? 1 : 0;
}
