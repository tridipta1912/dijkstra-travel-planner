#include "TravelPlanner.h"
#include <cassert>
#include <cmath>
#include <iostream>

using namespace std;

// Bellman-Ford reference oracle to verify Dijkstra's shortest path optimality.
double bellmanFordOracle(const Graph& graph, int src, int dst, const WeightConfig& config) {
    int n = graph.numCities();
    const double INF = 1e18;
    vector<double> dist(n, INF);
    dist[src] = 0.0;

    for (int iter = 0; iter < n - 1; ++iter) {
        bool changed = false;
        for (int eid = 0; eid < graph.numEdges(); ++eid) {
            const Edge& e = graph.getEdge(eid);
            if (dist[e.u] < INF) {
                double w = config.calculateEdgeWeight(e);
                if (dist[e.u] + w < dist[e.v]) {
                    dist[e.v] = dist[e.u] + w;
                    changed = true;
                }
            }
        }
        if (!changed) break;
    }
    return dist[dst] >= INF ? -1.0 : dist[dst];
}

// Verifies Dijkstra against Bellman-Ford on a weighted multi-edge graph.
int main() {
    cout << "Running test_dijkstra_oracle...\n";

    TravelPlanner planner;
    Graph& g = planner.getGraph();

    g.addEdge("Roorkee", "Delhi", "BUS", 180, 600, 185, "UPSRTC-101");
    g.addEdge("Roorkee", "Delhi", "TRAIN", 240, 300, 175, "12004-Shatabdi");
    g.addEdge("Roorkee", "Dehradun", "BUS", 60, 150, 70, "UTC-202");
    g.addEdge("Dehradun", "Mumbai", "FLIGHT", 120, 4000, 1450, "6E-405");
    g.addEdge("Delhi", "Mumbai", "FLIGHT", 120, 5000, 1150, "AI-101");
    g.addEdge("Delhi", "Mumbai", "TRAIN", 960, 800, 1384, "12952-Rajdhani");

    WeightConfig custom;
    custom.alphaTime = 0.5;
    custom.betaCost = 0.5;
    custom.gammaDist = 0.0;
    custom.modePenalties["BUS"] = 100.0;

    RouteResult res = planner.planRouteCustom("Roorkee", "Mumbai", custom);
    assert(res.found);
    assert(res.cacheStatus == "BYPASS");
    assert(res.pathEdges.size() == 2);
    assert(res.pathEdges[0] == 1); // Shatabdi train
    assert(res.pathEdges[1] == 5); // Rajdhani train

    // Verify against Bellman-Ford
    double oracleDist = bellmanFordOracle(g, g.getCityId("Roorkee"), g.getCityId("Mumbai"), custom);
    assert(abs(res.totalScore - oracleDist) < 1e-6);

    cout << "[PASS] test_dijkstra_oracle passed successfully!\n";
    return 0;
}
